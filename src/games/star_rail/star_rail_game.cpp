#include "games/star_rail/star_rail_game.h"

#include <cstring>
#include <vector>

#include "input/input_manager.h"
#include "input/handler/mouse_to_touch_input_handler.h"
#include "utils/aarch64.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/task_utils.h"

namespace unideskinput {

StarRailGame::StarRailGame() {
  SetIsHoyoGame(true);
  SetStartupDelay(0.0f);
  SetIl2CppRuntime(std::make_unique<StarRailIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<StarRailIl2CppRuntime>();
}

bool StarRailGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.miHoYo.hkrpg") == 0 ||
      strcmp(bundle_id, "com.HoYoverse.hkrpgoversea") == 0;
}

void StarRailGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = false;
  configuration.enable_legacy_input = true;
  configuration.mouse_x_axis_name = "mouse x";
  configuration.mouse_y_axis_name = "mouse y";
  configuration.base_scroll_sensitivity = 0.1f;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
  InputManager::GetInstance().AddInputHandler(
      std::make_unique<MouseToTouchInputHandler>(il2cpp_, GetTouchCallers()));
}

void StarRailGame::InitializePCMode() {
  SetupPCMode();
  SetupMouseCursor();
  SetupMouseInputOnUI();
  SetupHoverEffectOnUI();
  SetupGampadNavigationOnUI();
  SetupInControlEventUpdate();
  CheckIsShowSDKUI();
  LogInfo("star_rail: pc mode setup complete");
}

void StarRailGame::SetupPCMode() {
  void* func = il2cpp_->GetMethodPointer_UIUtils_IsPCMode();
  if (func == nullptr) {
    return;
  }

  void* target = il2cpp_->GetMethodPointer_AppUtils_IsWindowsPlatform();
  if (target == nullptr) {
    return;
  }

  void* bl = AssembleUtils::FindFirstBL(func, target, 100);
  if (bl == nullptr) {
    LogError("star_rail: cannot find IsWindowsPlatform in UIUtils.IsPCMode");
    return;
  }

  uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
}

void StarRailGame::SetupMouseCursor() {
  void* is_mobile_platform = il2cpp_->GetMethodPointer_AppUtils_IsMobilePlatform();
  if (is_mobile_platform == nullptr) {
    return;
  }

  std::vector<void*> functions;
  void* force_show_cursor = il2cpp_->GetMethodPointer_MouseInputController_ForceShowCursor();
  if (force_show_cursor != nullptr) {
    functions.push_back(force_show_cursor);
  }
  void* force_show_cursor_sdk = il2cpp_->GetMethodPointer_MouseInputController_ForceShowCursorBySDKUI();
  if (force_show_cursor_sdk != nullptr) {
    functions.push_back(force_show_cursor_sdk);
  }
  void* show_cursor = il2cpp_->GetMethodPointer_MouseInputController_ShowCursor();
  if (show_cursor != nullptr) {
    functions.push_back(show_cursor);
  }
  void* hide_cursor = il2cpp_->GetMethodPointer_MouseInputController_HideCursor();
  if (hide_cursor != nullptr) {
    functions.push_back(hide_cursor);
  }
  void* get_use_cursor_mode = il2cpp_->GetMethodPointer_MouseInputController_GetUseCursorMode();
  if (get_use_cursor_mode != nullptr) {
    functions.push_back(get_use_cursor_mode);
  }

  for (void* func : functions) {
    void* bl = AssembleUtils::FindFirstBL(func, is_mobile_platform, 100);
    if (bl != nullptr) {
      uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2};  // MOV X0, #0
      MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
    }
  }
}

void StarRailGame::SetupMouseInputOnUI() {
  void* func = il2cpp_->GetMethodPointer_InControlInputModule_Process();
  if (func == nullptr) {
    return;
  }
  void* process_mouse_events = il2cpp_->GetMethodPointer_InControlInputModule_ProcessMouseEvent();
  if (process_mouse_events == nullptr) {
    return;
  }
  void* process_touch_events = il2cpp_->GetMethodPointer_InControlInputModule_ProcessTouchEvents();
  if (process_touch_events == nullptr) {
    return;
  }

  // Skip if Process() already contains the call to ProcessMouseEvent()
  if (AssembleUtils::FindFirstBL(func, process_mouse_events, 100) != nullptr) {
    return;
  }

  // Otherwise we replace ProcessTouchEvents() with ProcessMouseEvent()
  void* bl = AssembleUtils::FindFirstBL(func, process_touch_events, 100);
  if (bl == nullptr) {
    LogError("star_rail: cannot find ProcessTouchEvents() in InControlInputModule.Process()");
    return;
  }

  uint32_t new_bl = aarch64::BuildBl(bl, process_mouse_events);
  if (new_bl == 0) {
    LogError("star_rail: failed to build BL instruction");
    return;
  }

  uint8_t data[sizeof(new_bl)];
  memcpy(data, &new_bl, sizeof(new_bl));
  MemoryUtils::WriteMemory(bl, data, sizeof(data));
}

void StarRailGame::SetupHoverEffectOnUI() {
  void* func = il2cpp_->GetMethodPointer_CustomButton_CanHover();
  if (func == nullptr) {
    return;
  }

  void* target = il2cpp_->GetMethodPointer_AppUtils_IsMobileOrCloudMobilePlatform();
  if (target == nullptr) {
    return;
  }

  void* bl = AssembleUtils::FindFirstBL(func, target, 100);
  if (bl == nullptr) {
    LogError("star_rail: cannot find IsMobileOrCloudMobilePlatform in CustomButton.CanHover");
    return;
  }

  uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2};  // MOV X0, #0
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
}

void StarRailGame::SetupGampadNavigationOnUI() {
  void* func = il2cpp_->GetMethodPointer_InControlActionsManager_Init();
  if (func == nullptr) {
    return;
  }

  void* target = il2cpp_->GetMethodPointer_AppUtils_IsApplePlatform();
  if (target == nullptr) {
    return;
  }

  void* bl = AssembleUtils::FindFirstBL(func, target, 100);
  if (bl == nullptr) {
    LogError("star_rail: cannot find IsApplePlatform in InControlActionsManager.Init()");
    return;
  }

  uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2};  // MOV X0, #0
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
}

void StarRailGame::SetupInControlEventUpdate() {
  void* func = il2cpp_->GetMethodPointer_MonoInControlEvent_Update();
  if (func == nullptr) {
    return;
  }

  void* target = il2cpp_->GetMethodPointer_AppUtils_IsWindowsPlatform();
  if (target == nullptr) {
    return;
  }

  void* bl = AssembleUtils::FindFirstBL(func, target, 1000);
  if (bl != nullptr) {
    uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
    MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));

    void* next = reinterpret_cast<void*>(reinterpret_cast<uint32_t*>(bl) + 1);
    void* bl2 = AssembleUtils::FindFirstBL(next, target, 1000);
    if (bl2 != nullptr) {
      MemoryUtils::WriteMemory(bl2, instruction, sizeof(instruction));
    }
  } else {
    LogError("star_rail: cannot find IsWindowsPlatform in MonoInControlEvent.Update()");
  }
}

void StarRailGame::CheckIsShowSDKUI() {
  TaskUtils::RunRepeatedTask("check_sdk_ui", 1.0f, [this]() {
    void* input_module = il2cpp_->GlobalVars_GetInControlInputModule();
    if (input_module == nullptr) {
      return;
    }
    bool is_show_sdk_ui = il2cpp_->InControlInputModule_IsShowSDKUI(input_module);
    InputManager::GetInstance().SetMouseInputEnable(!is_show_sdk_ui);
  });
}

std::vector<TouchCallerInfo> StarRailGame::GetTouchCallers() {
  std::vector<TouchCallerInfo> callers;
  void* easy_touch_update = il2cpp_->GetMethodPointer_EasyTouch_Update();
  if (easy_touch_update != nullptr) {
    callers.push_back({reinterpret_cast<intptr_t>(easy_touch_update), 512, 0});
  } else {
    LogError("star_rail: cannot find EasyTouch.Update()");
  }
  return callers;
}

}  // namespace unideskinput
