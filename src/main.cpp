#include <memory>

#include "games/game.h"
#include "games/game_registry.h"
#include "input/input_manager.h"
#include "utils/log.h"
#include "utils/platform_utils.h"
#include "utils/task_utils.h"

using namespace unideskinput;

__attribute__((constructor)) static void initialize(void) {
  constexpr int kMaxConnectAttempts = 100;
  constexpr float kWaitConnectInterval = 0.1f;
  constexpr float kWaitInitInterval = 1.0f;

  TaskUtils::RunInBackground([]() {
    // Keep the game alive for the lifetime of the injected dylib; game
    // implementations register long-lived callbacks and tasks that capture
    // their instance.
    static std::unique_ptr<Game> game = GameRegistry::CreateCurrentGame();

    // Games that must be patched as early as possible shorten this delay.
    const float startup_delay = game->GetStartupDelay();
    if (startup_delay > 0.0f) {
      TaskUtils::Sleep(startup_delay);
    }

    Il2CppRuntime* il2cpp = game->GetIl2CppRuntime();
    if (il2cpp == nullptr) {
      LogError("IL2CPP runtime is not initialized");
      return;
    }

    bool connected = false;
    for (int i = 0; i < kMaxConnectAttempts; i++) {
      if (il2cpp->Connect()) {
        connected = true;
        break;
      }
      TaskUtils::Sleep(kWaitConnectInterval);
    }

    if (!connected) {
      LogError("IL2CPP connect failed");
      return;
    }

    while (!il2cpp->IsReady()) {
      LogInfo("Waiting for IL2CPP init...");
      TaskUtils::Sleep(kWaitInitInterval);
    }

    TaskUtils::RunOnMainThread([]() {
      game->Initialize();
      PlatformUtils::StartTick([]() {
        InputManager::GetInstance().Tick();
      });
    });
  });
}
