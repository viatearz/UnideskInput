#pragma once

#include <memory>

#include "games/azur_promilia/azur_promilia_page_main_city.h"
#include "games/game.h"
#include "il2cpp/azur_promilia_runtime.h"

namespace unideskinput {

using il2cpp::azur_promilia::AzurPromiliaIl2CppRuntime;

class AzurPromiliaGame : public Game {
 public:
  AzurPromiliaGame();
  ~AzurPromiliaGame() = default;
  static bool MatchesBundleId(const char* bundle_id);
  void InitializeInput() override;
  void InitializePCMode() override;

 private:
  static void OnPageReqOpen(int id, void* varlist);
  static void OnPageOpened(int id, void* varlist);
  static void OnPageClosed(int id, void* varlist);
  void RefreshAOTBehaviorOnPlatform();
  void WaitAssembliesAndSetup();
  void SetupDynamicAtlasPadding();
  void SetupCameraMovement();
  void SetupMouseDragAndScroll();
  void PatchGetAllFingersNoAlloc();
  void PatchGetFingerCount();
  void DisableStandbyDetector();
  void RegisterUIEvents();

  static AzurPromiliaGame* instance_;
  AzurPromiliaIl2CppRuntime* il2cpp_;
  std::unique_ptr<AzurPromiliaPageMainCity> page_main_city_;
};

}  // namespace unideskinput
