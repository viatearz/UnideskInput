#pragma once

#include <string>
#include <vector>

#include "games/game.h"
#include "il2cpp/il2cpp_runtime.h"
#include "il2cpp/nikke_runtime.h"
#include "input/handler/mouse_to_touch_input_handler.h"

namespace unideskinput {

using il2cpp::nikke::NikkeIl2CppRuntime;
using il2cpp::nikke::SpeechWindowType;

class NikkeGame : public Game {
 public:
  NikkeGame();
  ~NikkeGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  static void OnViewFirstShown(void* view);
  static void OnViewLastHidden(void* view);
  static void OnSceneLoaded(void* scene, int* mode);
  static void OnBurstChange(void* event);
  static void OnCharacterDead(void* event);
  void WriteMiniGamePlatformMapping(void* method_pointer, int key, int value);
  void SetupTTSMiniGame();
  void SetupBFGCleanUpMiniGame();
  void SetupInTheMirrorMiniGame();
  void SetupBBQMasterMiniGame();
  void SetupMOGMiniGame();
  void SetupThreeCompanyRumbleMiniGame(void* view);
  void SetupPirateCafeMiniGame(void* view);
  void SetupDragonDungeonRunMiniGame(void* view);
  void SetupDessertRushMiniGame(void* view);
  void SetupGiftFactoryMiniGame(void* view);
  void SetupSubMenu(void* view);
  void SetupEpisodePlay(void* view);
  void StartEpisodeViewUpdate();
  void StopEpisodeViewUpdate();
  void PerformEpisodeViewUpdate();
  void SetChoiceButtonHotkey(void* choice_button, int index);
  void SetupSpotVictoryView(void* view);
  void SetupSpotDefeatView(void* view);
  void SetupSpotRegroupView(void* view);
  void SetupSpotScene();
  void SetupSpotSceneImpl();
  void SetupSpotHud();
  void SetupSpotTeamUI();
  void SetupSpotBurstUI();
  void RefreshSpotBurstUI();
  std::vector<TouchCallerInfo> GetTouchCallers();

  static NikkeGame* instance_;
  NikkeIl2CppRuntime* il2cpp_;
  void* text_display_ = nullptr;
  void* choice_display_ = nullptr;
  void* burst_switch_ = nullptr;
  SpeechWindowType last_dialogue_box_type_ = SpeechWindowType::Speech;
  int last_choice_count_ = 0;
};

}  // namespace unideskinput
