#pragma once

#include <vector>

#include "games/game.h"
#include "il2cpp/star_rail_runtime.h"
#include "input/handler/mouse_to_touch_input_handler.h"

namespace unideskinput {

using il2cpp::star_rail::StarRailIl2CppRuntime;

class StarRailGame : public Game {
 public:
  StarRailGame();
  ~StarRailGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  void SetupPCMode();
  void SetupMouseCursor();
  void SetupMouseInputOnUI();
  void SetupHoverEffectOnUI();
  void SetupGampadNavigationOnUI();
  void SetupInControlEventUpdate();
  void CheckIsShowSDKUI();
  std::vector<TouchCallerInfo> GetTouchCallers();

  StarRailIl2CppRuntime* il2cpp_;
};

}  // namespace unideskinput
