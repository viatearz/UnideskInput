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
  std::vector<int> SearchByteSequences();
  void SetupLayoutVersion(int offset);
  void SetupInputDeviceType(int offset);
  void SetupRewiredKeyboard();
  void SetupRewiredMouse();
  void CheckIsShowUnityView();
  std::vector<TouchCallerInfo> GetTouchCallers();

  GenshinIl2CppRuntime* il2cpp_;
};

}  // namespace unideskinput
