#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::nikke {

enum class NKUIViewType {
  None = 0,
  OverlaySpotDefeat = 1001,
  SpotVictory = 1002,
  OverlaySpotRegroup = 1004,
  SubMenu = 4012,
  EpisodePlayOverlay = 10002,
  SortOutPlay = 60002,
  DessertRushPlay = 60102,
  DDRPlay = 130011,
  RomanticValentinePlay = 140001,
  ThreeCompanyRumbleMain = 270001,
};

enum class TTSMiniGamePlatform {
  None = 0,
  Android = 1,
  iOS = 2,
  Standalone = 4,
};

enum class BTGPlayingPlatform {
  None = 0,
  Standalone = 1,
  Mobile = 2,
};

enum class MvgPlayingPlatform {
  None = 0,
  Android = 1,
  iOS = 2,
  Standalone = 4,
};

enum class BBQPlatformFlag {
  None = 0,
  Android = 1,
  iOS = 2,
  Standalone = 4,
};

enum class SpeechWindowType {
  Speech = 0,
  Monologue = 1,
  Narration = 2,
  Subtitles = 3,
  Self = 4,
  Choice = 5,
  Input = 6,
};

enum class SpotEventType {
  None = 0,
  CharacterDead = 10035,
  BurstChange = 11000,
};

enum class KeyMapState {
  None = 0,
  Scenario = 1,
  Spot = 3,
};

class NikkeIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  using Il2CppRuntimeBase::Il2CppRuntimeBase;

  void* System_Array_GetItem(void* array, int index);
  void* System_List_GetItem(void* instance, int index);
  void System_Dictionary_GetValues(void* instance, void** values);
  const char* System_Object_GetTypeName(void* object);
  int System_Array_GetCount(void* array);
  int System_List_GetCount(void* instance);
  int System_Dictionary_GetCount(void* instance);
  void* UnityEngine_GameObject_Find_NKUIManager();
  void* UnityEngine_GameObject_GetComponent(void* instance, void* type);
  void UnityEngine_GameObject_SetActive(void* instance, bool value);
  void* UnityEngine_Component_GetGameObject(void* instance);
  void UnityEngine_SceneManager_AddDelegate_SceneLoaded(void* func);
  std::string UnityEngine_Scene_GetName(void* scene);
  void* UnityEngine_UnityAction_New(void* object, intptr_t method_ptr);
  void UnityEngine_UI_Text_SetText(void* instance, void* value);
  void* UnityEngine_UI_Text_GetType();
  void* UnityEngine_Object_GetName(void* instance);
  void* UnityEngine_GameObject_GetTransform(void* instance);
  void* UnityEngine_Component_GetTransform(void* instance);
  void* UnityEngine_Transform_Find(void* instance, const char* name);
  int UnityEngine_Transform_GetChildCount(void* instance);
  void* UnityEngine_Transform_GetChild(void* instance, int index);
  void* UnityEngine_Transform_GetParent(void* instance);
  NKUIViewType NKUIInternalView_GetViewType(void* instance);
  void* NKUIManager_GetType();
  void NKUIManager_AddDelegate_ViewFirstShown(void* instance, void* func);
  void NKUIManager_AddDelegate_ViewLastHidden(void* instance, void* func);
  void* ViewSubMenu_GetControlSettingButton(void* instance);
  void* ViewSubMenu_GetMethodInfo_OnClickControlSetting(void* instance);
  void* ViewRomanticValentinePlay_GetBoardPcHotkeys(void* instance);
  void* ViewRomanticValentinePlay_GetKitchenHandler(void* instance);
  void* ViewRomanticValentinePlay_GetTableHandler(void* instance);
  void* ViewRomanticValentinePlay_GetMaidHandler(void* instance);
  void* ViewRomanticValentinePlay_GetTrashCan(void* instance);
  void* RomanticValentinePlayKitchenHandler_GetKitchenTables(void* instance);
  void* RomanticValentinePlayKitchenTable_GetBoardPcHotkey(void* instance);
  void* RomanticValentinePlayTableHandler_GetTables(void* instance);
  void* RomanticValentinePlayTable_GetBoardPcHotkey(void* instance);
  void* RomanticValentinePlayMaidHandler_GetMaids(void* instance);
  void* RomanticValentinePlayMaid_GetBoardPcHotkey(void* instance);
  void* RomanticValentinePlayTrashCan_GetBoardPcHotkey(void* instance);
  void* ViewDessertRushPlay_GetPauseButton(void* instance);
  void* ViewDessertRushPlay_GetLeftSortButton(void* instance);
  void* ViewDessertRushPlay_GetRightSortButton(void* instance);
  void* ViewSortOutPlay_GetPauseButton(void* instance);
  void* ViewSortOutPlay_GetLeftSortButton(void* instance);
  void* ViewSortOutPlay_GetRightSortButton(void* instance);
  void* ViewDDRPlay_GetPauseButton(void* instance);
  void* ViewDDRPlay_GetSkillButton(void* instance);
  void* ViewThreeCompanyRumbleMain_GetPauseButton(void* instance);
  void* ViewThreeCompanyRumbleMain_GetLeftUltimateButton(void* instance);
  void* ViewThreeCompanyRumbleMain_GetRightUltimateButton(void* instance);
  void* ViewSpotVictory_GetNextStageButton(void* instance);
  void* ViewSpotVictory_GetEventNextStageButton(void* instance);
  void* ViewSpotVictory_GetStaticsDataButton(void* instance);
  void* ViewOverlaySpotDefeat_GetRetryButton(void* instance);
  void* ViewOverlaySpotDefeat_GetTeamSetButton(void* instance);
  void* ViewOverlaySpotDefeat_GetStaticsDataButton(void* instance);
  void* ViewOverlaySpotDefeat_GetBackButton(void* instance);
  void* ViewOverlaySpotRegroup_GetRetryButton(void* instance);
  void* ViewOverlaySpotRegroup_GetStageInfoButton(void* instance);
  void* ViewOverlaySpotRegroup_GetStaticsDataButton(void* instance);
  void* ViewOverlaySpotRegroup_GetExitButton(void* instance);
  void* ScenarioExecutorBase_GetScenarioComponentProvider();
  void* ScenarioComponentProvider_GetScenarioComponents(void* instance);
  void* FunctionDisplayBase_GetAutoButton(void* instance);
  void* FunctionDisplayBase_GetLogButton(void* instance);
  void* FunctionDisplayBase_GetSkipButton(void* instance);
  void* TextDisplay_GetCurrentDialogueBox(void* instance);
  SpeechWindowType DialogueBox_GetDialogueBoxType(void* instance);
  void* SelfDialogueBox_GetChoiceButton(void* instance);
  void* ChoiceDisplay_GetChoiceButtons(void* instance);
  void* SpotManagement_GetInstance();
  bool SpotManagement_IsMultiplayManagement();
  void SpotManagement_RegisterObserver(SpotEventType spot_event_type, void* func);
  void* SpotManagement_GetUISpotHudControl();
  void* SpotManagement_GetUITeamControll();
  void* SpotManagement_GetUIBurstControl();
  void* UISpotHudControl_GetHotKeyObjectEsc(void* instance);
  void* UISpotHudControl_GetHotKeyObjectAutoAim(void* instance);
  void* UISpotHudControl_GetHotKeyTextAutoAim(void* instance);
  void* UISpotHudControl_GetHotKeyObjectAutoSkill(void* instance);
  void* UISpotHudControl_GetHotKeyTextAutoSkill(void* instance);
  void* UITeamControll_GetTeamInfo(void* instance);
  void* UITeamInfo_GetCharacterUIList(void* instance);
  void* NKCharacterFunctionUI_GetPCButton(void* instance);
  void* NKCharacterFunctionUI_GetButtonText(void* instance);
  void* NKCharacterFunctionUI_GetForcedCoverButtonText(void* instance);
  void* UIBurstControl_GetBurstSwitch(void* instance);
  void* UIBurstSwitch_GetBurstStack(void* instance);
  void* UIBurstSwitch_GetKeyList(void* instance);
  void* NKCharacterBurstSkillUI_GetHotkeyObject(void* instance);
  void* NKCharacterBurstSkillUI_GetHotkeyText(void* instance);
  void NKDeveloperOptionsRuntime_SetEnablePC(bool value);
  void* KeyMapper_GetKeyName(KeyMapState state, const char* action_name, const char* default_value);
  void ButtonExtension_NKAddListener(void* button, void* action);
  void* GetMethodPointer_UnityEngine_Application_GetPlatform();
  void* GetMethodPointer_TTSPlatform_GetCurrentPlatform();
  void* GetMethodPointer_TTSPlatform_CanUseKeyboard();
  void* GetMethodPointer_BoomTheGhostUtility_EvaluatePlatform();
  void* GetMethodPointer_MvgPlatform_GetCurrentPlatform();
  void* GetMethodPointer_BBQPlatformKeyHandler_EvaluateActivity();
  void* GetMethodPointer_TouchInputEvent_IsDown();
  void* GetMethodPointer_TouchInputEvent_GetInputScreenPosition();
  void* GetMethodPointer_TouchInputEvent_IsPointerOverUIObject();
};

}  // namespace il2cpp::nikke
