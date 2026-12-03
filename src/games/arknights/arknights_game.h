#pragma once

#include <vector>

#include "games/game.h"
#include "il2cpp/arknights_runtime.h"
#include "input/handler/mouse_to_touch_input_handler.h"

namespace unideskinput {

using il2cpp::arknights::ArknightsIl2CppRuntime;

class ArknightsGame : public Game {
 public:
  ArknightsGame();
  ~ArknightsGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 protected:
  PluginSettings GetDefaultSettings() const override;

 private:
  static bool IsPCMode();
  static bool IsU8ViewOpen(void* object);
  static void MaskSdkViewState(void* object, int new_state);
  static void UnmaskSdkViewState(void* object, int new_state);
  std::vector<TouchCallerInfo> GetTouchCallers();

  ArknightsIl2CppRuntime* il2cpp_;
  static int sdk_view_state_mask_;
};

}  // namespace unideskinput
