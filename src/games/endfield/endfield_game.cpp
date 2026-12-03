#include "games/endfield/endfield_game.h"

#include <cstring>

#include "input/input_manager.h"
#include "utils/log.h"
#include "utils/task_utils.h"

namespace unideskinput {

using il2cpp::core::UnityEngine::RuntimePlatform;
using il2cpp::endfield::InputType;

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
    LogInfo("endfield: pc mode setup complete");
  };

  TaskUtils::WaitUntil(0.1f, condition, callback);
}

}  // namespace unideskinput
