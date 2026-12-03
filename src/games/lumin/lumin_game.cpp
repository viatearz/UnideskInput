#include "games/lumin/lumin_game.h"

#include <cstring>

#include "input/input_manager.h"
#include "utils/log.h"
#include "utils/task_utils.h"

namespace unideskinput {

LuminGame::LuminGame() {
  SetIl2CppRuntime(std::make_unique<LuminIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<LuminIl2CppRuntime>();
}

bool LuminGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.zhuziplay.lvmengnew.op") == 0;
}

void LuminGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = true;
  configuration.enable_legacy_input = false;
  configuration.resolution_may_change = true;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
}

void LuminGame::InitializePCMode() {
  auto condition = [this]() {
    return il2cpp_->GameLoader_GetType() != nullptr;
  };

  auto callback = [this]() {
    il2cpp_->GameLoader_SetIsPCMode(true);
    il2cpp_->GameLoader_SetNeedHideCursor(true);
    LogInfo("lumin: pc mode setup complete");
  };

  TaskUtils::WaitUntil(1.0f, condition, callback);
}

}  // namespace unideskinput
