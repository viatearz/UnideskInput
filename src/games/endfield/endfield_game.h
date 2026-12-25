#pragma once

#include "games/game.h"
#include "il2cpp/endfield_runtime.h"

namespace unideskinput {

using il2cpp::endfield::EndfieldIl2CppRuntime;

class EndfieldGame : public Game {
 public:
  EndfieldGame();
  ~EndfieldGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  void SetupGamepadInput();

  EndfieldIl2CppRuntime* il2cpp_;
};

}  // namespace unideskinput
