#include "games/genshin/genshin_game.h"

#include <cstring>

#include "games/genshin/genshin_legacy_input_handler.h"
#include "input/input_manager.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/platform_utils.h"
#include "utils/task_utils.h"
#include "utils/unity_utils.h"

namespace unideskinput {

GenshinGame::GenshinGame() {
  SetIsHoyoGame(true);
  SetStartupDelay(0.0f);
  SetIl2CppRuntime(std::make_unique<GenshinIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<GenshinIl2CppRuntime>();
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
  std::vector<int> offsets = SearchByteSequences();
  SetupLayoutVersion(offsets[0]);
  SetupInputDeviceType(offsets[1]);
  SetupRewiredKeyboard();
  SetupRewiredMouse();
  CheckIsShowUnityView();
  LogInfo("genshin: pc mode setup complete");
}

std::vector<int> GenshinGame::SearchByteSequences() {
  std::string path = GetUnityLibraryPath();
  std::vector<std::vector<uint8_t>> patterns;
  patterns.push_back(std::vector<uint8_t>{
      0xE8, 0x03, 0x00, 0xAA, 0x1F, 0x2C, 0x00, 0x71,
      0x6D, 0x01, 0x00, 0x54, 0x1F, 0x65, 0x00, 0x71,
      0xA0, 0x00, 0x00, 0x54, 0x1F, 0x8D, 0x00, 0x71});
  patterns.push_back(std::vector<uint8_t>{
      0x1F, 0x2C, 0x00, 0x71, 0xAD, 0x02, 0x00, 0x54,
      0x1F, 0x88, 0x00, 0x71, 0x48, 0x04, 0x00, 0x54,
      0xE8, 0x03, 0x00, 0x2A, 0x29, 0x00, 0x80, 0x52,
      0x28, 0x21, 0xC8, 0x9A, 0x09, 0x40, 0xA0, 0xD2,
      0xC9, 0x00, 0xC0, 0xF2, 0x1F, 0x01, 0x09, 0xEA});

  return PlatformUtils::SearchBytesInFile(path.c_str(), patterns);
}

void GenshinGame::SetupLayoutVersion(int offset) {
  if (offset < 0) {
    LogError("genshin: cannot find byte sequence of InitLayoutVersion()");
    return;
  }

  void* bl = reinterpret_cast<void*>(il2cpp_->GetBaseAddress() + offset - 4);

  void* target = il2cpp_->GetMethodPointer_Miscs_GetApplicationPlatform();
  if (target == nullptr) {
    return;
  }

  if (!AssembleUtils::IsBL(bl, target)) {
    LogError("genshin: cannot find Miscs.GetApplicationPlatform() in InitLayoutVersion()");
    return;
  }

  uint8_t instruction[] = {0x40, 0x00, 0x80, 0xD2};  // MOV X0, #2
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
}

void GenshinGame::SetupInputDeviceType(int offset) {
  if (offset < 0) {
    LogError("genshin: cannot find byte sequence of InitInputDeviceType()");
    return;
  }

  void* bl = reinterpret_cast<void*>(il2cpp_->GetBaseAddress() + offset - 4);

  void* target = il2cpp_->GetMethodPointer_UnityEngine_Application_GetPlatform();
  if (target == nullptr) {
    return;
  }

  if (!AssembleUtils::IsBL(bl, target)) {
    LogError("genshin: cannot find Application.platform in InitInputDeviceType()");
    return;
  }

  uint8_t instruction[] = {0x40, 0x00, 0x80, 0xD2};  // MOV X0, #2
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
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
