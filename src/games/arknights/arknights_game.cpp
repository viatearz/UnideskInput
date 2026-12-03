#include "games/arknights/arknights_game.h"

#include <cstring>
#include <vector>

#include "input/input_manager.h"
#include "input/handler/mouse_to_touch_input_handler.h"
#include "utils/log.h"
#include "utils/platform_utils.h"

namespace unideskinput {

int ArknightsGame::sdk_view_state_mask_ = 0;

ArknightsGame::ArknightsGame() {
  SetIl2CppRuntime(std::make_unique<ArknightsIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<ArknightsIl2CppRuntime>();
}

// Only the CN build has been tested. Other region builds may fail if they ship
// a different Unity version.
bool ArknightsGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.hypergryph.arknights") == 0 ||
      strcmp(bundle_id, "tw.txwy.ios.arknights") == 0 ||
      strcmp(bundle_id, "com.YoStarKR.Arknights") == 0 ||
      strcmp(bundle_id, "com.YoStarJP.Arknights") == 0 ||
      strcmp(bundle_id, "com.YoStarEN.Arknights") == 0;
}

PluginSettings ArknightsGame::GetDefaultSettings() const {
  PluginSettings settings;
  settings.mouse_scroll_source = PlatformUtils::IsMac()
      ? MouseScrollSource::AppKit
      : MouseScrollSource::GCMouse;
  return settings;
}

void ArknightsGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = true;
  configuration.enable_legacy_input = true;
  configuration.resolution_may_change = true;
  configuration.base_scroll_sensitivity = 0.1f;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
  InputManager::GetInstance().AddInputHandler(
      std::make_unique<MouseToTouchInputHandler>(il2cpp_, GetTouchCallers()));
}

void ArknightsGame::InitializePCMode() {
  il2cpp_->DeviceInfoUtil_Set_Hotfix0_IsPCMode(
      reinterpret_cast<void*>(&ArknightsGame::IsPCMode));

  il2cpp_->SDKHelper_Set_Hotfix0_IsU8ViewOpen(
      reinterpret_cast<void*>(&ArknightsGame::IsU8ViewOpen));

  il2cpp_->SDKHelper_Set_Hotfix0_MaskSdkViewState(
      reinterpret_cast<void*>(&ArknightsGame::MaskSdkViewState));

  il2cpp_->SDKHelper_Set_Hotfix0_UnmaskSdkViewState(
      reinterpret_cast<void*>(&ArknightsGame::UnmaskSdkViewState));

  LogInfo("arknights: pc mode setup complete");
}

bool ArknightsGame::IsPCMode() {
  return true;
}

bool ArknightsGame::IsU8ViewOpen(void* object) {
  return sdk_view_state_mask_ != 0;
}

void ArknightsGame::MaskSdkViewState(void* object, int new_state) {
  sdk_view_state_mask_ |= new_state;
}

void ArknightsGame::UnmaskSdkViewState(void* object, int new_state) {
  sdk_view_state_mask_ &= ~new_state;
}

std::vector<TouchCallerInfo> ArknightsGame::GetTouchCallers() {
  std::vector<TouchCallerInfo> callers;

  void* touch_wrapper_get_touch_0 =
      il2cpp_->GetMethodPointer_TouchWrapper_GetTouch0();
  if (touch_wrapper_get_touch_0 != nullptr) {
    intptr_t addr = reinterpret_cast<intptr_t>(touch_wrapper_get_touch_0);
    // Directly calls Input.touchCount
    callers.push_back({addr, 0x78, 0});
    // Directly calls Input.touches, indirectly calls Input.touchCount
    callers.push_back({addr, 0x78, 1});
  } else {
    LogError("arknights: cannot find TouchWrapper.get_Touch0()");
  }

  void* touch_wrapper_get_touches =
      il2cpp_->GetMethodPointer_TouchWrapper_GetTouchesFromInputTouches();
  if (touch_wrapper_get_touches != nullptr) {
    intptr_t addr = reinterpret_cast<intptr_t>(touch_wrapper_get_touches);
    // Directly calls Input.touches, indirectly calls Input.touchCount
    callers.push_back({addr, 0x160, 1});
  } else {
    LogError("arknights: cannot find TouchWrapper.GetTouchesFromInputTouches()");
  }

  void* touch_input_controller_update =
      il2cpp_->GetMethodPointer_TouchInputController_Update();
  if (touch_input_controller_update != nullptr) {
    intptr_t addr = reinterpret_cast<intptr_t>(touch_input_controller_update);
    // Directly calls Input.touchCount
    callers.push_back({addr, 0x5E4, 0});
  } else {
    LogError("arknights: cannot find TouchInputController.Update()");
  }

  void* touch_input_controller_update2 =
      il2cpp_->GetMethodPointer_TorappuTouchInputController_UpdateTouchInfo();
  if (touch_input_controller_update2 != nullptr) {
    intptr_t addr = reinterpret_cast<intptr_t>(touch_input_controller_update2);
    // Directly calls TouchWrapper.TouchCount, which tail-calls Input.touchCount
    callers.push_back({addr, 0x668, 0});
  } else {
    LogError("arknights: cannot find TorappuTouchInputController._UpdateTouchInfo()");
  }

  return callers;
}

}  // namespace unideskinput
