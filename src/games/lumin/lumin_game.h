#pragma once

#include "games/game.h"
#include "il2cpp/lumin_runtime.h"

namespace unideskinput {

using il2cpp::lumin::LuminIl2CppRuntime;

class LuminGame : public Game {
 public:
  LuminGame();
  ~LuminGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  LuminIl2CppRuntime* il2cpp_;
};

}  // namespace unideskinput
