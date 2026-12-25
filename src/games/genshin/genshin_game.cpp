#include "games/genshin/genshin_game.h"

#include <cstdint>
#include <cstring>

#include "games/genshin/genshin_caller_matcher.h"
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
  HookApplicationPlatform();
  SetupRewiredKeyboard();
  SetupRewiredMouse();
  CheckIsShowUnityView();
  LogInfo("genshin: pc mode setup complete");
}

void GenshinGame::HookApplicationPlatform() {
  void* miscs_get_platform = il2cpp_->GetMethodPointer_Miscs_GetApplicationPlatform();
  if (miscs_get_platform != nullptr) {
    AssembleUtils::Redirect(miscs_get_platform, reinterpret_cast<void*>(&Miscs_GetApplicationPlatform));
  }

  // Application.get_platform() is only two instructions (MOV X0, #8; RET), so
  // the three-instruction trampoline would overwrite the next function. Reuse
  // Application.get_isMobilePlatform() as the landing area instead.
  void* get_platform = il2cpp_->GetMethodPointer_UnityEngine_Application_GetPlatform();
  void* is_mobile_platform = il2cpp_->GetMethodPointer_UnityEngine_Application_GetIsMobilePlatform();
  if (get_platform != nullptr && is_mobile_platform != nullptr) {
    // Step 1: Use three instructions to hook Application.get_isMobilePlatform().
    AssembleUtils::Redirect(is_mobile_platform, reinterpret_cast<void*>(&Application_IsMobilePlatform));

    // Step 2: Place the trampoline right after those three instructions.
    void* trampoline = reinterpret_cast<void*>(reinterpret_cast<intptr_t>(is_mobile_platform) + sizeof(uint32_t) * 3);
    AssembleUtils::Redirect(trampoline, reinterpret_cast<void*>(&Application_GetPlatform));

    // Step 3: Patch Application.get_platform() with a single B to the trampoline.
    uint32_t b_jump = aarch64::BuildB(get_platform, trampoline);
    MemoryUtils::WriteMemory(get_platform, reinterpret_cast<uint8_t*>(&b_jump), sizeof(b_jump));
  }
}

int GenshinGame::Miscs_GetApplicationPlatform() {
  void* addr = __builtin_return_address(0);
  if (IsPcPlatformCaller_MiscsGetApplicationPlatform(addr)) {
    return static_cast<int>(RuntimePlatform::WindowsPlayer);
  } else {
    return static_cast<int>(RuntimePlatform::IPhonePlayer);
  }
}

int GenshinGame::Application_GetPlatform() {
  void* addr = __builtin_return_address(0);
  if (IsPcPlatformCaller_ApplicationGetPlatform(addr)) {
    return static_cast<int>(RuntimePlatform::WindowsPlayer);
  } else {
    return static_cast<int>(RuntimePlatform::IPhonePlayer);
  }
}

bool GenshinGame::Application_IsMobilePlatform() {
  void* addr = __builtin_return_address(0);
  if (IsPcPlatformCaller_ApplicationIsMobilePlatform(addr)) {
    return false;
  } else {
    return true;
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

}  // namespace unideskinput
