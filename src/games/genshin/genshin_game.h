#pragma once

#include <vector>

#include "games/game.h"
#include "il2cpp/genshin_runtime.h"
#include "input/handler/mouse_to_touch_input_handler.h"

namespace unideskinput {

using il2cpp::genshin::GenshinIl2CppRuntime;

class GenshinGame : public Game {
 public:
  GenshinGame();
  ~GenshinGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  static int Miscs_GetApplicationPlatform();
  static int Application_GetPlatform();
  static bool Application_IsMobilePlatform();
  void HookApplicationPlatform();
  void SetupRewiredKeyboard();
  void SetupRewiredMouse();
  void CheckIsShowUnityView();
  std::vector<TouchCallerInfo> GetTouchCallers();
  bool IsLayoutManagerInitFunc(void* addr);
  bool IsInputManagerInitFunc(void* addr);

  static GenshinGame* instance_;
  GenshinIl2CppRuntime* il2cpp_;
  void* layout_manager_init_func_ = nullptr;
  void* input_manager_init_func_ = nullptr;
};

}  // namespace unideskinput
