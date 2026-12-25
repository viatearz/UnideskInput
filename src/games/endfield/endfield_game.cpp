#include "games/endfield/endfield_game.h"

#include <dlfcn.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "input/input_manager.h"
#include "utils/aarch64.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/task_utils.h"

namespace unideskinput {

using il2cpp::core::UnityEngine::RuntimePlatform;
using il2cpp::endfield::InputType;

namespace {

// Beyond.Input.GamepadKeyCode enum values.
constexpr int kGamepadKeyLeftMenuBtn = 19;
constexpr int kGamepadKeyRightMenuBtn = 20;

using Il2CppDomainGetFunc = void* (*)();
using Il2CppDomainGetAssembliesFunc = void** (*)(void* domain, size_t* size);
using Il2CppAssemblyGetImageFunc = void* (*)(void* assembly);
using Il2CppImageGetNameFunc = const char* (*)(void* image);
using Il2CppClassFromNameFunc = void* (*)(void* image, const char* ns, const char* name);
using Il2CppClassGetMethodFromNameFunc = void* (*)(void* klass, const char* name, int args_count);

bool ImageNameMatches(const char* actual, const char* expected) {
  if (actual == nullptr || expected == nullptr) {
    return false;
  }
  if (strcmp(actual, expected) == 0) {
    return true;
  }
  // Also accept matching without the trailing ".dll" suffix.
  const size_t expected_len = strlen(expected);
  if (expected_len > 4 && strcmp(expected + expected_len - 4, ".dll") == 0) {
    return strlen(actual) == expected_len - 4 &&
        strncmp(actual, expected, expected_len - 4) == 0;
  }
  return false;
}

void* ResolveIl2CppMethodPointer(const std::string& unity_path,
    const char* image_name, const char* ns, const char* class_name,
    const char* method_name, int args_count) {
  void* handle = dlopen(unity_path.c_str(), RTLD_NOLOAD | RTLD_LAZY);
  if (handle == nullptr) {
    handle = RTLD_DEFAULT;
  }

  auto domain_get = reinterpret_cast<Il2CppDomainGetFunc>(dlsym(handle, "il2cpp_domain_get"));
  auto get_assemblies = reinterpret_cast<Il2CppDomainGetAssembliesFunc>(dlsym(handle, "il2cpp_domain_get_assemblies"));
  auto assembly_get_image = reinterpret_cast<Il2CppAssemblyGetImageFunc>(dlsym(handle, "il2cpp_assembly_get_image"));
  auto image_get_name = reinterpret_cast<Il2CppImageGetNameFunc>(dlsym(handle, "il2cpp_image_get_name"));
  auto class_from_name = reinterpret_cast<Il2CppClassFromNameFunc>(dlsym(handle, "il2cpp_class_from_name"));
  auto get_method = reinterpret_cast<Il2CppClassGetMethodFromNameFunc>(dlsym(handle, "il2cpp_class_get_method_from_name"));

  if (domain_get == nullptr || get_assemblies == nullptr ||
      assembly_get_image == nullptr || image_get_name == nullptr ||
      class_from_name == nullptr || get_method == nullptr) {
    LogError("endfield: failed to resolve il2cpp runtime exports");
    return nullptr;
  }

  void* domain = domain_get();
  if (domain == nullptr) {
    return nullptr;
  }

  size_t assembly_count = 0;
  void** assemblies = get_assemblies(domain, &assembly_count);
  if (assemblies == nullptr) {
    return nullptr;
  }

  for (size_t i = 0; i < assembly_count; ++i) {
    void* image = assembly_get_image(assemblies[i]);
    if (image == nullptr) {
      continue;
    }
    const char* name = image_get_name(image);
    if (!ImageNameMatches(name, image_name)) {
      continue;
    }
    void* klass = class_from_name(image, ns, class_name);
    if (klass == nullptr) {
      return nullptr;
    }
    void* method = get_method(klass, method_name, args_count);
    if (method == nullptr) {
      return nullptr;
    }
    return *reinterpret_cast<void* const*>(method);
  }

  return nullptr;
}

// Locates the jump table and switch base of _CheckGamepadKeyCode's dispatch
// block:
//   ADRP Xtable, ...; ADD Xtable, Xtable, ...
//   ...
//   ADR  Xbase, switch_base
//   LDRH Woff, [Xtable, Xidx, LSL #1]
//   ADD  Xbase, Xbase, Xoff, LSL #2
//   BR   Xbase
bool FindGamepadSwitchTable(void* func, const uint16_t** jump_table_out,
    uintptr_t* switch_base_out) {
  uint32_t* start = reinterpret_cast<uint32_t*>(AssembleUtils::SkipIndirectCalls(func));
  constexpr int kMaxDispatchScan = 64;

  uint32_t* br_inst = nullptr;
  for (int i = 0; i < kMaxDispatchScan; ++i) {
    if ((start[i] & 0xFFFFFC1Fu) == 0xD61F0000u) {  // BR Xn
      br_inst = start + i;
      break;
    }
  }
  if (br_inst == nullptr) {
    return false;
  }

  int table_reg = -1;
  uint32_t* ldrh_inst = nullptr;
  uintptr_t switch_base = 0;
  for (uint32_t* q = br_inst - 1; q >= start && q >= br_inst - 6; --q) {
    if (ldrh_inst == nullptr && (*q & 0xFFE0FC00u) == 0x78607800u) {  // LDRH Wt, [Xn, Xm, LSL #1]
      ldrh_inst = q;
      table_reg = static_cast<int>((*q >> 5) & 0x1Fu);
    } else if (switch_base == 0 && aarch64::IsAdr(*q)) {
      switch_base = aarch64::GetAdrTarget(q);
    }
  }
  if (ldrh_inst == nullptr || switch_base == 0) {
    return false;
  }

  for (uint32_t* q = ldrh_inst - 2; q >= start && q >= ldrh_inst - 32; --q) {
    if (aarch64::IsAdrl(q, table_reg)) {
      *jump_table_out = reinterpret_cast<const uint16_t*>(aarch64::GetAdrlTarget(q));
      *switch_base_out = switch_base;
      return true;
    }
  }

  return false;
}

bool PatchSwitchCaseIsMobile(const uint16_t* jump_table, uintptr_t switch_base,
    int case_index, void* get_is_mobile) {
  void* case_addr = reinterpret_cast<void*>(
      switch_base + static_cast<uintptr_t>(jump_table[case_index]) * 4);
  void* bl = AssembleUtils::FindFirstBL(case_addr, get_is_mobile, 16);
  if (bl == nullptr) {
    return false;
  }
  // MOV X0, #1
  uint8_t mov_x0_one[] = {0x20, 0x00, 0x80, 0xD2};
  MemoryUtils::WriteMemory(bl, mov_x0_one, sizeof(mov_x0_one));
  return true;
}

}  // namespace

EndfieldGame::EndfieldGame() {
  SetIl2CppRuntime(std::make_unique<EndfieldIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<EndfieldIl2CppRuntime>();
}

bool EndfieldGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.hypergryph.endfield") == 0 ||
      strcmp(bundle_id, "com.gryphline.endfield.ios") == 0;
}

void EndfieldGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = true;
  configuration.enable_legacy_input = true;
  configuration.mouse_x_axis_name = "MouseAxis1";
  configuration.mouse_y_axis_name = "MouseAxis2";
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
}

void EndfieldGame::InitializePCMode() {
  // Wait for DeviceInfo.Init() to be called, it will set the initial input type
  // to touch.
  auto condition = [this]() {
    return il2cpp_->DeviceInfo_GetInputType() == InputType::Touch;
  };

  auto callback = [this]() {
    il2cpp_->DeviceInfo_SetPlatform(RuntimePlatform::WindowsPlayer);
    il2cpp_->DeviceInfo_SetInputType(InputType::Keyboard);
    SetupGamepadInput();
    LogInfo("endfield: pc mode setup complete");
  };

  TaskUtils::WaitUntil(0.1f, condition, callback);
}

void EndfieldGame::SetupGamepadInput() {
  const std::string unity_path = GetUnityLibraryPath();
  void* get_is_mobile = ResolveIl2CppMethodPointer(
      unity_path, "Common.Beyond.dll", "Beyond", "DeviceInfo", "get_isMobile", 0);
  if (get_is_mobile == nullptr) {
    LogError("endfield: failed to resolve Beyond.DeviceInfo.get_isMobile");
    return;
  }
  get_is_mobile = AssembleUtils::SkipIndirectCalls(get_is_mobile);

  void* check_gamepad_key = ResolveIl2CppMethodPointer(
      unity_path, "Input.Beyond.dll", "Beyond.Input", "InputManager", "_CheckGamepadKeyCode", -1);
  if (check_gamepad_key == nullptr) {
    LogError("endfield: failed to resolve Beyond.Input.InputManager._CheckGamepadKeyCode");
    return;
  }

  const uint16_t* jump_table = nullptr;
  uintptr_t switch_base = 0;
  if (!FindGamepadSwitchTable(check_gamepad_key, &jump_table, &switch_base)) {
    LogError("endfield: failed to locate _CheckGamepadKeyCode switch table");
    return;
  }

  // Only route LeftMenuBtn (Back/Map) and RightMenuBtn (Start/Menu) through
  // iOS InputSystem so Rewired does not map Back onto Start, while keeping all
  // gameplay/combat buttons and triggers on Rewired.
  bool patched_left = PatchSwitchCaseIsMobile(
      jump_table, switch_base, kGamepadKeyLeftMenuBtn, get_is_mobile);
  bool patched_right = PatchSwitchCaseIsMobile(
      jump_table, switch_base, kGamepadKeyRightMenuBtn, get_is_mobile);

  char msg[128];
  snprintf(msg, sizeof(msg),
      "endfield: patched gamepad menu isMobile checks (left=%d, right=%d)",
      patched_left ? 1 : 0, patched_right ? 1 : 0);
  LogInfo(msg);
}

}  // namespace unideskinput
