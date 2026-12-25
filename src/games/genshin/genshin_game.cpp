#include "games/genshin/genshin_game.h"

#include <cstdint>
#include <cstring>

#include "games/genshin/genshin_legacy_input_handler.h"
#include "il2cpp/il2cpp_runtime.h"
#include "input/input_manager.h"
#include "utils/aarch64.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/platform_utils.h"
#include "utils/task_utils.h"

using il2cpp::core::UnityEngine::RuntimePlatform;

namespace unideskinput {

namespace {

// LayoutManager runtime mobile platform bitmask check (bits 8, 11, 35):
//   MOV W8, W0; MOV W9, #1; LSL X8, X9, X8; MOV X9, #0x900; MOVK X9, #0x8, LSL #32
bool MatchesLayoutManagerMobileMaskFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x2A0003E8 && p[1] == 0x52800029 && p[2] == 0x9AC82128 &&
         p[3] == 0xD2812009 && p[4] == 0xF2C00109;
}

// InputManager init PC/Android hot-switch feature gate:
//   CMP W0, #2; B.NE +0x14; MOV W0, #1; LDP X29, X30, [SP, #0x10]; LDP X20, X19, [SP], #0x20; RET; BL ...; CMP W0, #0xB
bool MatchesInputManagerAutoSwitchGateFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x7100081F && p[1] == 0x540000A1 && p[2] == 0x52800020 &&
         p[3] == 0xA9417BFD && p[5] == 0xD65F03C0 && p[7] == 0x71002C1F;
}

// Paimon menu / settings layout PC check:
//   CMP W0, #7; B.EQ +0xC; CMP W0, #2; B.NE +0x2C; LDR X8, [X19]; ...; LDR X8, [X8, X9]; CBZ X8, ...
bool MatchesPaimonMenuPCCheckFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x71001C1F && p[1] == 0x54000060 && p[2] == 0x7100081F &&
         p[3] == 0x54000161 && p[4] == 0xF9400268 && p[6] == 0xF8696908 &&
         p[7] == 0xB4000248;
}

bool IsRuntimePCPlatformCaller(void* addr) {
  static void* layout_mobile_mask_caller = nullptr;
  static void* input_autoswitch_gate_caller = nullptr;
  static void* paimon_menu_pc_caller = nullptr;

  if (addr != nullptr &&
      (addr == layout_mobile_mask_caller ||
       addr == input_autoswitch_gate_caller ||
       addr == paimon_menu_pc_caller)) {
    return true;
  }

  if (layout_mobile_mask_caller == nullptr && MatchesLayoutManagerMobileMaskFunc(addr)) {
    layout_mobile_mask_caller = addr;
    LogInfo("genshin: matched LayoutManager runtime mobile check");
    return true;
  }
  if (input_autoswitch_gate_caller == nullptr && MatchesInputManagerAutoSwitchGateFunc(addr)) {
    input_autoswitch_gate_caller = addr;
    LogInfo("genshin: matched InputManager auto-switch gate");
    return true;
  }
  if (paimon_menu_pc_caller == nullptr && MatchesPaimonMenuPCCheckFunc(addr)) {
    paimon_menu_pc_caller = addr;
    LogInfo("genshin: matched Paimon menu PC check");
    return true;
  }

  return false;
}

}  // namespace

GenshinGame* GenshinGame::instance_ = nullptr;

GenshinGame::GenshinGame() {
  SetIsHoyoGame(true);
  SetStartupDelay(0.0f);
  SetIl2CppRuntime(std::make_unique<GenshinIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<GenshinIl2CppRuntime>();
  instance_ = this;
}

bool GenshinGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.miHoYo.Yuanshen") == 0 ||
      strcmp(bundle_id, "com.miHoYo.GenshinImpact") == 0;
}

void GenshinGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = false;
  configuration.enable_legacy_input = false;
  configuration.base_scroll_sensitivity = 0.1f;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
  InputManager::GetInstance().AddInputHandler(
      std::make_unique<GenshinLegacyInputHandler>(il2cpp_));
  InputManager::GetInstance().AddInputHandler(
      std::make_unique<MouseToTouchInputHandler>(il2cpp_, GetTouchCallers()));
}

void GenshinGame::InitializePCMode() {
  SetupLayoutVersion();
  SetupInputDeviceType();
  SetupRewiredKeyboard();
  SetupRewiredMouse();
  CheckIsShowUnityView();
  LogInfo("genshin: pc mode setup complete");
}

void GenshinGame::SetupLayoutVersion() {
  void* func = il2cpp_->GetMethodPointer_Miscs_GetApplicationPlatform();
  if (func != nullptr) {
    AssembleUtils::Redirect(func, reinterpret_cast<void*>(&Miscs_GetApplicationPlatform));
  }
}

int GenshinGame::Miscs_GetApplicationPlatform() {
  void* addr = __builtin_return_address(0);
  if (instance_ != nullptr && instance_->IsLayoutManagerInitFunc(addr)) {
    return static_cast<int>(RuntimePlatform::WindowsPlayer);
  } else {
    return static_cast<int>(RuntimePlatform::IPhonePlayer);
  }
}

void GenshinGame::SetupInputDeviceType() {
  // Application.get_platform() is only two instructions (MOV X0, #8; RET), so
  // the three-instruction trampoline would overwrite the next function. Reuse
  // Application.get_isMobilePlatform() as the landing area instead.
  void* get_platform = il2cpp_->GetMethodPointer_UnityEngine_Application_GetPlatform();
  if (get_platform == nullptr) {
    return;
  }

  void* is_mobile_platform = il2cpp_->GetMethodPointer_UnityEngine_Application_GetIsMobilePlatform();
  if (is_mobile_platform == nullptr) {
    return;
  }

  // Step 1: Use two instructions to make Application.get_isMobilePlatform()
  // always return false so control switching stays in PC UI mode.
  uint8_t return_false[] = {0x00, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6};
  MemoryUtils::WriteMemory(is_mobile_platform, return_false, sizeof(return_false));

  // Step 2: Place the trampoline right after those two instructions.
  void* trampoline = reinterpret_cast<void*>(reinterpret_cast<intptr_t>(is_mobile_platform) + 8);
  AssembleUtils::Redirect(trampoline, reinterpret_cast<void*>(&Application_GetPlatform));

  // Step 3: Patch Application.get_platform() with a single B to the trampoline.
  uint32_t b_jump = aarch64::BuildB(get_platform, trampoline);
  MemoryUtils::WriteMemory(get_platform, reinterpret_cast<uint8_t*>(&b_jump), sizeof(b_jump));
}

int GenshinGame::Application_GetPlatform() {
  void* addr = __builtin_return_address(0);
  if ((instance_ != nullptr && instance_->IsInputManagerInitFunc(addr)) ||
      IsRuntimePCPlatformCaller(addr)) {
    return static_cast<int>(RuntimePlatform::WindowsPlayer);
  } else {
    return static_cast<int>(RuntimePlatform::IPhonePlayer);
  }
}

void GenshinGame::SetupRewiredKeyboard() {
  void* func = il2cpp_->GetMethodPointer_ConfigVars_GetPlatformVar_disableKeyboard();
  if (func == nullptr) {
    LogError("genshin: cannot find ConfigVars.GetPlatformVar_disableKeyboard()");
    return;
  }

  uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6};  // return false
  MemoryUtils::WriteMemory(func, instruction, sizeof(instruction));
}

void GenshinGame::SetupRewiredMouse() {
  void* func = il2cpp_->GetMethodPointer_ConfigVars_GetPlatformVar_disableMouse();
  if (func == nullptr) {
    LogError("genshin: cannot find ConfigVars.GetPlatformVar_disableMouse()");
    return;
  }

  uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6};  // return false
  MemoryUtils::WriteMemory(func, instruction, sizeof(instruction));
}

void GenshinGame::CheckIsShowUnityView() {
  TaskUtils::RunRepeatedTask("check_unity_view", 1.0f, []() {
    bool is_show_unity_view = PlatformUtils::IsUnityViewInUIWindow();
    InputManager::GetInstance().SetMouseInputEnable(is_show_unity_view);
  });
}

std::vector<TouchCallerInfo> GenshinGame::GetTouchCallers() {
  std::vector<TouchCallerInfo> callers;
  void* easy_touch_update = il2cpp_->GetMethodPointer_EasyTouch_Update();
  if (easy_touch_update != nullptr) {
    callers.push_back({reinterpret_cast<intptr_t>(easy_touch_update), 512, 0});
  } else {
    LogError("genshin: cannot find EasyTouch.Update()");
  }
  return callers;
}

namespace {

bool MatchesLayoutManagerInitFunc(void* addr) {
  uint32_t* p = reinterpret_cast<uint32_t*>(addr);
  int matches = 0;
  for (int i = 0; i < 10; i++, p++) {
    uint32_t inst = *p;
    // CMP W0, #0xB
    if (inst == 0x71002C1F) {
      matches++;
    }
    // CMP W0, #0x19
    else if (inst == 0x7100641F) {
      matches++;
    }
    // CMP W0, #0x22
    else if (inst == 0x7100881F) {
      matches++;
    }
    // CMP W0, #0x23
    else if (inst == 0x71008C1F) {
      matches++;
    }
  }
  return matches == 4;
}

bool MatchesInputManagerInitFunc(void* addr) {
  uint32_t* p = reinterpret_cast<uint32_t*>(addr);
  int matches = 0;
  for (int i = 0; i < 10; i++, p++) {
    uint32_t inst = *p;
    //  CMP W0, #0xB
    if (inst == 0x71002C1F) {
      matches++;
    }
    // CMP W0, #0x22
    else if (inst == 0x7100881F) {
      matches++;
    }
    // MOV X9, #0x602000000 (two instructions)
    else if (inst == 0xD2A04009) {
      matches++;
    }
    else if (inst == 0xF2C000C9) {
      matches++;
    }
  }
  return matches == 4;
}

} // namespace

bool GenshinGame::IsLayoutManagerInitFunc(void* addr) {
  if (layout_manager_init_func_ == nullptr) {
    if (MatchesLayoutManagerInitFunc(addr)) {
      layout_manager_init_func_ = addr;
      LogInfo("genshin: found caller address inside LayoutManager.Init()");
    }
  }
  return addr == layout_manager_init_func_;
}

bool GenshinGame::IsInputManagerInitFunc(void* addr) {
  if (input_manager_init_func_ == nullptr) {
    if (MatchesInputManagerInitFunc(addr)) {
      input_manager_init_func_ = addr;
      LogInfo("genshin: found caller address inside InputManager.Init()");
    }
  }
  return addr == input_manager_init_func_;
}

}  // namespace unideskinput
