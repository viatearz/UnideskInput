#include "games/nikke/nikke_game.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "input/input_manager.h"
#include "input/handler/mouse_to_touch_input_handler.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/task_utils.h"

using il2cpp::core::UnityEngine::RuntimePlatform;
using namespace il2cpp::nikke;

namespace unideskinput {

namespace {

constexpr const char* kEpisodeViewUpdateTask = "episode_view_update";

void* GetTransform(NikkeIl2CppRuntime* il2cpp, void* object) {
  if (object == nullptr) {
    LogError("nikke: GetTransform: object must not be null");
    return nullptr;
  }

  void* transform;
  const char* type_name = il2cpp->System_Object_GetTypeName(object);
  if (strcmp(type_name, "UnityEngine.Transform") == 0) {
    transform = object;
  } else if (strcmp(type_name, "UnityEngine.GameObject") == 0) {
    transform = il2cpp->UnityEngine_GameObject_GetTransform(object);
  } else {
    transform = il2cpp->UnityEngine_Component_GetTransform(object);
  }
  return transform;
}

void* FindChild(NikkeIl2CppRuntime* il2cpp, void* object,
    const char* path) {
  if (object == nullptr) {
    LogError("nikke: FindChild: object must not be null");
    return nullptr;
  }
  if (path == nullptr) {
    LogError("nikke: FindChild: path must not be null");
    return nullptr;
  }

  return il2cpp->UnityEngine_Transform_Find(
      GetTransform(il2cpp, object), path);
}

void SetActive(NikkeIl2CppRuntime* il2cpp, void* object,
    const char* path, bool active) {
  void* transform = FindChild(il2cpp, object, path);
  if (transform == nullptr) {
    std::string message = std::string("nikke: cannot find transform at ") +
        (path != nullptr ? path : "<null>");
    LogError(message.c_str());
    return;
  }

  void* game_object =
      il2cpp->UnityEngine_Component_GetGameObject(transform);
  il2cpp->UnityEngine_GameObject_SetActive(game_object, active);
}

void SetText(NikkeIl2CppRuntime* il2cpp, void* object, const char* path,
    void* text) {
  void* transform = FindChild(il2cpp, object, path);
  if (transform == nullptr) {
    std::string message = std::string("nikke: cannot find transform at ") +
        (path != nullptr ? path : "<null>");
    LogError(message.c_str());
    return;
  }

  void* game_object =
      il2cpp->UnityEngine_Component_GetGameObject(transform);
  void* type = il2cpp->UnityEngine_UI_Text_GetType();
  void* component =
      il2cpp->UnityEngine_GameObject_GetComponent(game_object, type);
  if (component == nullptr) {
    LogError("nikke: cannot find component UnityEngine.UI.Text");
    return;
  }

  il2cpp->UnityEngine_UI_Text_SetText(component, text);
}

}  // namespace

NikkeGame* NikkeGame::instance_ = nullptr;

NikkeGame::NikkeGame() {
  SetIl2CppRuntime(std::make_unique<NikkeIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<NikkeIl2CppRuntime>();
  instance_ = this;
}

bool NikkeGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.proximabeta.nikke") == 0 ||
      strcmp(bundle_id, "com.gamamobi.nikke") == 0 ||
      strcmp(bundle_id, "com.tencent.nikke") == 0;
}

void NikkeGame::InitializeInput() {
  InputConfiguration configuration;
  configuration.enable_input_system_input = true;
  configuration.enable_legacy_input = true;
  configuration.base_scroll_sensitivity = 0.1f;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
  InputManager::GetInstance().AddInputHandler(
      std::make_unique<MouseToTouchInputHandler>(il2cpp_, GetTouchCallers()));
}

void NikkeGame::InitializePCMode() {
  auto condition = [this]() {
    return il2cpp_->UnityEngine_GameObject_Find_NKUIManager() != nullptr;
  };

  auto callback = [this]() {
    void* ui_manager_obj = il2cpp_->UnityEngine_GameObject_Find_NKUIManager();
    void* ui_manager = il2cpp_->UnityEngine_GameObject_GetComponent(ui_manager_obj, il2cpp_->NKUIManager_GetType());
    il2cpp_->NKUIManager_AddDelegate_ViewFirstShown(ui_manager,
        reinterpret_cast<void*>(&NikkeGame::OnViewFirstShown));

    il2cpp_->NKUIManager_AddDelegate_ViewLastHidden(ui_manager,
        reinterpret_cast<void*>(&NikkeGame::OnViewLastHidden));

    il2cpp_->UnityEngine_SceneManager_AddDelegate_SceneLoaded(
        reinterpret_cast<void*>(&NikkeGame::OnSceneLoaded));

    SetupTTSMiniGame();
    SetupBFGCleanUpMiniGame();
    SetupInTheMirrorMiniGame();
    SetupBBQMasterMiniGame();
    SetupMOGMiniGame();

    LogInfo("nikke: pc mode setup complete");
  };

  TaskUtils::WaitUntil(0.1f, condition, callback);
}

void NikkeGame::OnViewFirstShown(void* view) {
  if (view == nullptr || instance_ == nullptr) {
    return;
  }

  using enum NKUIViewType;

  NKUIViewType view_type = instance_->il2cpp_->NKUIInternalView_GetViewType(view);

  switch (view_type) {
    case ThreeCompanyRumbleMain:
      instance_->SetupThreeCompanyRumbleMiniGame(view);
      break;
    case DessertRushPlay:
      instance_->SetupDessertRushMiniGame(view);
      break;
    case RomanticValentinePlay:
      instance_->SetupPirateCafeMiniGame(view);
      break;
    case DDRPlay:
      instance_->SetupDragonDungeonRunMiniGame(view);
      break;
    case SortOutPlay:
      instance_->SetupGiftFactoryMiniGame(view);
      break;
    case SubMenu:
      instance_->SetupSubMenu(view);
      break;
    case EpisodePlayOverlay:
      TaskUtils::RunDelayed(0.5f, [&]() {
        instance_->SetupEpisodePlay(view);
      });
      break;
    case SpotVictory:
      instance_->SetupSpotVictoryView(view);
      break;
    case OverlaySpotDefeat:
      instance_->SetupSpotDefeatView(view);
      break;
    case OverlaySpotRegroup:
      instance_->SetupSpotRegroupView(view);
      break;
    default:
      break;
  }
}

void NikkeGame::OnViewLastHidden(void* view) {
  if (view == nullptr || instance_ == nullptr) {
    return;
  }

  using enum NKUIViewType;

  NKUIViewType view_type = instance_->il2cpp_->NKUIInternalView_GetViewType(view);

  switch (view_type) {
    case EpisodePlayOverlay:
      instance_->StopEpisodeViewUpdate();
    default:
      break;
  }
}

void NikkeGame::OnSceneLoaded(void* scene, int* mode) {
  if (scene == nullptr || instance_ == nullptr) {
    return;
  }

  std::string name = instance_->il2cpp_->UnityEngine_Scene_GetName(scene);

  if (name == "NKSpotScene") {
    instance_->SetupSpotScene();
  }
}

void NikkeGame::WriteMiniGamePlatformMapping(void* method_pointer, int key, int value) {
  void* array = AssembleUtils::FindFirstADRLTarget(method_pointer);
  if (array == nullptr) {
    LogError("nikke: cannot find the minigame platform mapping array");
    return;
  }

  void* address = static_cast<uint8_t*>(array) + sizeof(int) * key;

  uint8_t data[sizeof(value)];
  memcpy(data, &value, sizeof(value));
  MemoryUtils::WriteMemory(address, data, sizeof(data));
}

void NikkeGame::SetupTTSMiniGame() {
  void* method_pointer = il2cpp_->GetMethodPointer_TTSPlatform_GetCurrentPlatform();
  int key = static_cast<int>(RuntimePlatform::IPhonePlayer);
  int value = static_cast<int>(TTSMiniGamePlatform::Standalone);
  WriteMiniGamePlatformMapping(method_pointer, key, value);

  void* can_use_keyboard = il2cpp_->GetMethodPointer_TTSPlatform_CanUseKeyboard();
  void* get_platform = il2cpp_->GetMethodPointer_UnityEngine_Application_GetPlatform();
  if (can_use_keyboard != nullptr && get_platform != nullptr) {
    void* bl = AssembleUtils::FindFirstBL(can_use_keyboard, get_platform, 10);
    if (bl != nullptr) {
      uint8_t instruction[] = {0x40, 0x00, 0x80, 0xD2};  // MOV X0, #2
      MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
    } else {
      LogError("nikke: cannot find Application.platform in TTSPlatform.CanUseKeyboard");
    }
  }
}

void NikkeGame::SetupBFGCleanUpMiniGame() {
  void* method_pointer = il2cpp_->GetMethodPointer_BoomTheGhostUtility_EvaluatePlatform();
  int key = static_cast<int>(RuntimePlatform::IPhonePlayer);
  int value = static_cast<int>(BTGPlayingPlatform::Standalone);
  WriteMiniGamePlatformMapping(method_pointer, key, value);
}

void NikkeGame::SetupInTheMirrorMiniGame() {
  void* method_pointer = il2cpp_->GetMethodPointer_MvgPlatform_GetCurrentPlatform();
  int key = static_cast<int>(RuntimePlatform::IPhonePlayer);
  int value = static_cast<int>(MvgPlayingPlatform::Standalone);
  WriteMiniGamePlatformMapping(method_pointer, key, value);
}

void NikkeGame::SetupBBQMasterMiniGame() {
  void* method_pointer = il2cpp_->GetMethodPointer_BBQPlatformKeyHandler_EvaluateActivity();
  int key = static_cast<int>(RuntimePlatform::IPhonePlayer);
  int value = static_cast<int>(BBQPlatformFlag::Standalone);
  WriteMiniGamePlatformMapping(method_pointer, key, value);
}

void NikkeGame::SetupMOGMiniGame() {
  il2cpp_->NKDeveloperOptionsRuntime_SetEnablePC(true);
}

void NikkeGame::SetupSubMenu(void* view) {
  void* control_setting_button = il2cpp_->ViewSubMenu_GetControlSettingButton(view);
  void* button_obj = il2cpp_->UnityEngine_Component_GetGameObject(control_setting_button);
  il2cpp_->UnityEngine_GameObject_SetActive(button_obj, true);

  void* button_action_method = il2cpp_->ViewSubMenu_GetMethodInfo_OnClickControlSetting(view);
  if (button_action_method != nullptr) {
    intptr_t button_action_ptr = reinterpret_cast<intptr_t>(button_action_method);
    void* button_action = il2cpp_->UnityEngine_UnityAction_New(view, button_action_ptr);
    il2cpp_->ButtonExtension_NKAddListener(control_setting_button, button_action);
  }
}

void NikkeGame::SetupThreeCompanyRumbleMiniGame(void* view) {
  void* pause_button = il2cpp_->ViewThreeCompanyRumbleMain_GetPauseButton(view);
  SetActive(il2cpp_, pause_button, "board_base/board_pc_hotkey_coinsinrushshowdown", true);

  void* left_ultimate_button = il2cpp_->ViewThreeCompanyRumbleMain_GetLeftUltimateButton(view);
  SetActive(il2cpp_, left_ultimate_button, "board_btn/board_pc_hotkey_coinsinrushshowdown", true);

  void* right_ultimate_button = il2cpp_->ViewThreeCompanyRumbleMain_GetRightUltimateButton(view);
  SetActive(il2cpp_, right_ultimate_button, "board_btn/board_pc_hotkey_coinsinrushshowdown", true);
}

void NikkeGame::SetupDessertRushMiniGame(void* view) {
  void* pause_button = il2cpp_->ViewDessertRushPlay_GetPauseButton(view);
  SetActive(il2cpp_, pause_button, "board_base/board_pc_hotkey", true);

  void* left_sort_button = il2cpp_->ViewDessertRushPlay_GetLeftSortButton(view);
  SetActive(il2cpp_, left_sort_button, "board_base/img_bg/board_pc_hotkey", true);

  void* right_sort_button = il2cpp_->ViewDessertRushPlay_GetRightSortButton(view);
  SetActive(il2cpp_, right_sort_button, "board_base/img_bg/board_pc_hotkey", true);
}

void NikkeGame::SetupPirateCafeMiniGame(void* view) {
  void* board_pc_hotkeys = il2cpp_->ViewRomanticValentinePlay_GetBoardPcHotkeys(view);
  int count = il2cpp_->System_Array_GetCount(board_pc_hotkeys);
  for (int i = 0; i < count; i++) {
    void* board_pc_hotkey = il2cpp_->System_Array_GetItem(board_pc_hotkeys, i);
    il2cpp_->UnityEngine_GameObject_SetActive(board_pc_hotkey, true);
  }

  void* kitchen_handler = il2cpp_->ViewRomanticValentinePlay_GetKitchenHandler(view);
  void* kitchen_tables = il2cpp_->RomanticValentinePlayKitchenHandler_GetKitchenTables(kitchen_handler);
  int kitchen_table_count = il2cpp_->System_List_GetCount(kitchen_tables);
  for (int i = 0; i < kitchen_table_count; i++) {
    void* kitchen_table = il2cpp_->System_List_GetItem(kitchen_tables, i);
    void* board_pc_hotkey = il2cpp_->RomanticValentinePlayKitchenTable_GetBoardPcHotkey(kitchen_table);
    il2cpp_->UnityEngine_GameObject_SetActive(board_pc_hotkey, true);
  }

  void* table_handler = il2cpp_->ViewRomanticValentinePlay_GetTableHandler(view);
  void* tables_dict = il2cpp_->RomanticValentinePlayTableHandler_GetTables(table_handler);
  int table_count = il2cpp_->System_Dictionary_GetCount(tables_dict);
  std::vector<void*> tables(table_count);
  il2cpp_->System_Dictionary_GetValues(tables_dict, tables.data());
  for (int i = 0; i < table_count; i++) {
    void* board_pc_hotkey = il2cpp_->RomanticValentinePlayTable_GetBoardPcHotkey(tables[i]);
    il2cpp_->UnityEngine_GameObject_SetActive(board_pc_hotkey, true);
  }

  void* maid_handler = il2cpp_->ViewRomanticValentinePlay_GetMaidHandler(view);
  void* maids = il2cpp_->RomanticValentinePlayMaidHandler_GetMaids(maid_handler);
  int maid_count = il2cpp_->System_List_GetCount(maids);
  for (int i = 0; i < maid_count; i++) {
    void* maid = il2cpp_->System_List_GetItem(maids, i);
    void* board_pc_hotkey = il2cpp_->RomanticValentinePlayMaid_GetBoardPcHotkey(maid);
    il2cpp_->UnityEngine_GameObject_SetActive(board_pc_hotkey, true);
  }

  void* trash_can = il2cpp_->ViewRomanticValentinePlay_GetTrashCan(view);
  ;
  void* board_pc_hotkey = il2cpp_->RomanticValentinePlayTrashCan_GetBoardPcHotkey(trash_can);
  il2cpp_->UnityEngine_GameObject_SetActive(board_pc_hotkey, true);
}

void NikkeGame::SetupDragonDungeonRunMiniGame(void* view) {
  void* pause_button = il2cpp_->ViewDDRPlay_GetPauseButton(view);
  SetActive(il2cpp_, pause_button, "board_base/board_pc_hotkey", true);

  void* skill_button = il2cpp_->ViewDDRPlay_GetSkillButton(view);
  SetActive(il2cpp_, skill_button, "board_base/board_pc_hotkey", true);
}

void NikkeGame::SetupGiftFactoryMiniGame(void* view) {
  void* pause_button = il2cpp_->ViewSortOutPlay_GetPauseButton(view);
  SetActive(il2cpp_, pause_button, "board_base/board_pc_hotkey", true);

  void* left_sort_button = il2cpp_->ViewSortOutPlay_GetLeftSortButton(view);
  SetActive(il2cpp_, left_sort_button, "board_base/img_bg/board_pc_hotkey", true);

  void* right_sort_button = il2cpp_->ViewSortOutPlay_GetRightSortButton(view);
  SetActive(il2cpp_, right_sort_button, "board_base/img_bg/board_pc_hotkey", true);
}

void NikkeGame::SetupEpisodePlay(void* view) {
  void* provider = il2cpp_->ScenarioExecutorBase_GetScenarioComponentProvider();
  void* scenario_components = il2cpp_->ScenarioComponentProvider_GetScenarioComponents(provider);
  int count = il2cpp_->System_List_GetCount(scenario_components);
  for (int i = 0; i < count; i++) {
    void* scenario_component = il2cpp_->System_List_GetItem(scenario_components, i);
    const char* type_name = il2cpp_->System_Object_GetTypeName(scenario_component);
    std::string type_str{type_name};
    if (type_str.ends_with("FunctionDisplay")) {
      void* auto_button = il2cpp_->FunctionDisplayBase_GetAutoButton(scenario_component);
      SetActive(il2cpp_, auto_button, "board_base/board_pc_hotkey", true);
      void* log_button = il2cpp_->FunctionDisplayBase_GetLogButton(scenario_component);
      SetActive(il2cpp_, log_button, "board_base/board_pc_hotkey", true);
      void* skip_button = il2cpp_->FunctionDisplayBase_GetSkipButton(scenario_component);
      SetActive(il2cpp_, skip_button, "board_base/board_pc_hotkey", true);
    } else if (type_str.ends_with("TextDisplay")) {
      text_display_ = scenario_component;
    } else if (type_str.ends_with("ChoiceDisplay")) {
      choice_display_ = scenario_component;
    }
  }

  // Monitor dynamically created choice buttons
  StartEpisodeViewUpdate();
}

void NikkeGame::StartEpisodeViewUpdate() {
  TaskUtils::RunRepeatedTask(kEpisodeViewUpdateTask, 0.1f, [&]() {
    PerformEpisodeViewUpdate();
  });
}

void NikkeGame::StopEpisodeViewUpdate() {
  TaskUtils::CancelTask(kEpisodeViewUpdateTask);
}

void NikkeGame::PerformEpisodeViewUpdate() {
  if (choice_display_ != nullptr) {
    void* choice_buttons = il2cpp_->ChoiceDisplay_GetChoiceButtons(choice_display_);
    int count = il2cpp_->System_List_GetCount(choice_buttons);
    if (count != last_choice_count_) {
      for (int i = 0; i < count; i++) {
        void* choice_button = il2cpp_->System_List_GetItem(choice_buttons, i);
        SetChoiceButtonHotkey(choice_button, i);
      }
    }
    last_choice_count_ = count;
  }

  if (text_display_ != nullptr) {
    void* dialogue_box = il2cpp_->TextDisplay_GetCurrentDialogueBox(text_display_);
    if (dialogue_box != nullptr) {
      SpeechWindowType dialogue_box_type = il2cpp_->DialogueBox_GetDialogueBoxType(dialogue_box);
      if (dialogue_box_type == SpeechWindowType::Self &&
          dialogue_box_type != last_dialogue_box_type_) {
        void* choice_button = il2cpp_->SelfDialogueBox_GetChoiceButton(dialogue_box);
        SetChoiceButtonHotkey(choice_button, 0);
      }
      last_dialogue_box_type_ = dialogue_box_type;
    }
  }
}

void NikkeGame::SetChoiceButtonHotkey(void* choice_button, int index) {
  SetActive(il2cpp_, choice_button, "board_base/board_pc_hotkey", true);

  std::string action_name = "choice" + std::to_string(index);
  void* text = il2cpp_->KeyMapper_GetKeyName(KeyMapState::Scenario, action_name.c_str(), "None");
  SetText(il2cpp_, choice_button, "board_base/board_pc_hotkey/txt_hotkey", text);
}

void NikkeGame::SetupSpotVictoryView(void* view) {
  void* next_stage_button = il2cpp_->ViewSpotVictory_GetNextStageButton(view);
  SetActive(il2cpp_, next_stage_button, "board_base/board_pc_hotkey", true);

  void* event_next_stage_button = il2cpp_->ViewSpotVictory_GetEventNextStageButton(view);
  SetActive(il2cpp_, event_next_stage_button, "board_base/board_pc_hotkey", true);

  void* statics_data_button = il2cpp_->ViewSpotVictory_GetStaticsDataButton(view);
  SetActive(il2cpp_, statics_data_button, "board_base/board_pc_hotkey", true);

  SetActive(il2cpp_, view, "board_base/board_contents/##_board_touchtext/btn_backbutton_hotkeyonly/board_base/board_pc_hotkey", true);
}

void NikkeGame::SetupSpotDefeatView(void* view) {
  void* retry_button = il2cpp_->ViewOverlaySpotDefeat_GetRetryButton(view);
  SetActive(il2cpp_, retry_button, "board_base/board_pc_hotkey", true);

  void* team_set_button = il2cpp_->ViewOverlaySpotDefeat_GetTeamSetButton(view);
  SetActive(il2cpp_, team_set_button, "board_base/board_pc_hotkey", true);

  void* statics_data_button = il2cpp_->ViewOverlaySpotDefeat_GetStaticsDataButton(view);
  SetActive(il2cpp_, statics_data_button, "board_base/board_pc_hotkey", true);

  void* back_button = il2cpp_->ViewOverlaySpotDefeat_GetBackButton(view);
  SetActive(il2cpp_, back_button, "board_base/board_pc_hotkey", true);
}

void NikkeGame::SetupSpotRegroupView(void* view) {
  void* retry_button = il2cpp_->ViewOverlaySpotRegroup_GetRetryButton(view);
  SetActive(il2cpp_, retry_button, "board_base/board_pc_hotkey", true);

  void* stage_info_button = il2cpp_->ViewOverlaySpotRegroup_GetStageInfoButton(view);
  SetActive(il2cpp_, stage_info_button, "board_base/board_pc_hotkey", true);

  void* statics_data_button = il2cpp_->ViewOverlaySpotRegroup_GetStaticsDataButton(view);
  SetActive(il2cpp_, statics_data_button, "board_base/board_pc_hotkey", true);

  void* exit_button = il2cpp_->ViewOverlaySpotRegroup_GetExitButton(view);
  SetActive(il2cpp_, exit_button, "board_base/board_pc_hotkey", true);
}

void NikkeGame::SetupSpotScene() {
  auto condition = [this]() {
    return il2cpp_->SpotManagement_GetInstance() != nullptr &&
        il2cpp_->SpotManagement_GetUISpotHudControl() != nullptr &&
        il2cpp_->SpotManagement_GetUITeamControll() != nullptr &&
        il2cpp_->SpotManagement_GetUIBurstControl() != nullptr;
  };

  auto callback = [&]() {
    if (il2cpp_->SpotManagement_IsMultiplayManagement())
      return;
    SetupSpotHud();
    SetupSpotTeamUI();
    SetupSpotBurstUI();
  };

  TaskUtils::WaitUntil(1.0f, condition, callback);
}

void NikkeGame::SetupSpotHud() {
  void* hud_control = il2cpp_->SpotManagement_GetUISpotHudControl();

  void* hotkey_object_esc = il2cpp_->UISpotHudControl_GetHotKeyObjectEsc(hud_control);
  il2cpp_->UnityEngine_GameObject_SetActive(hotkey_object_esc, true);

  void* hotkey_object_auto_aim = il2cpp_->UISpotHudControl_GetHotKeyObjectAutoAim(hud_control);
  il2cpp_->UnityEngine_GameObject_SetActive(hotkey_object_auto_aim, true);

  void* hotkey_text_auto_aim = il2cpp_->UISpotHudControl_GetHotKeyTextAutoAim(hud_control);
  void* key_name_auto_aim = il2cpp_->KeyMapper_GetKeyName(KeyMapState::Spot, "ChangeAutoAim", "None");
  il2cpp_->UnityEngine_UI_Text_SetText(hotkey_text_auto_aim, key_name_auto_aim);

  void* hotkey_object_auto_skill = il2cpp_->UISpotHudControl_GetHotKeyObjectAutoSkill(hud_control);
  il2cpp_->UnityEngine_GameObject_SetActive(hotkey_object_auto_skill, true);

  void* hotkey_text_auto_skill = il2cpp_->UISpotHudControl_GetHotKeyTextAutoSkill(hud_control);
  void* key_name_auto_skill = il2cpp_->KeyMapper_GetKeyName(KeyMapState::Spot, "ChangeAutoSkill", "None");
  il2cpp_->UnityEngine_UI_Text_SetText(hotkey_text_auto_skill, key_name_auto_skill);
}

void NikkeGame::SetupSpotTeamUI() {
  void* team_control = il2cpp_->SpotManagement_GetUITeamControll();

  void* team_info = il2cpp_->UITeamControll_GetTeamInfo(team_control);
  void* chara_ui_list = il2cpp_->UITeamInfo_GetCharacterUIList(team_info);
  int count = il2cpp_->System_List_GetCount(chara_ui_list);
  for (int i = 0; i < count; i++) {
    void* chara_ui = il2cpp_->System_List_GetItem(chara_ui_list, i);
    void* pc_button = il2cpp_->NKCharacterFunctionUI_GetPCButton(chara_ui);
    il2cpp_->UnityEngine_GameObject_SetActive(pc_button, true);

    void* button_text = il2cpp_->NKCharacterFunctionUI_GetButtonText(chara_ui);
    int chara_index = i + 1;
    std::string button_action = "ChangeFocusCharacter" + std::to_string(chara_index);
    void* button_key_name = il2cpp_->KeyMapper_GetKeyName(KeyMapState::Spot, button_action.c_str(), "None");
    il2cpp_->UnityEngine_UI_Text_SetText(button_text, button_key_name);

    void* forced_cover_button_text = il2cpp_->NKCharacterFunctionUI_GetForcedCoverButtonText(chara_ui);
    void* forced_cover_key_name = il2cpp_->KeyMapper_GetKeyName(KeyMapState::Spot, "ChangeForceCover", "None");
    il2cpp_->UnityEngine_UI_Text_SetText(forced_cover_button_text, forced_cover_key_name);
  }
}

void NikkeGame::SetupSpotBurstUI() {
  void* burst_control = il2cpp_->SpotManagement_GetUIBurstControl();

  burst_switch_ = il2cpp_->UIBurstControl_GetBurstSwitch(burst_control);

  il2cpp_->SpotManagement_RegisterObserver(SpotEventType::BurstChange,
      reinterpret_cast<void*>(&NikkeGame::OnBurstChange));
  il2cpp_->SpotManagement_RegisterObserver(SpotEventType::CharacterDead,
      reinterpret_cast<void*>(&NikkeGame::OnCharacterDead));
}

void NikkeGame::RefreshSpotBurstUI() {
  if (burst_switch_ == nullptr) {
    return;
  }

  void* burst_stack = il2cpp_->UIBurstSwitch_GetBurstStack(burst_switch_);
  void* key_list = il2cpp_->UIBurstSwitch_GetKeyList(burst_switch_);
  int burst_ui_count = il2cpp_->System_List_GetCount(burst_stack);
  int key_count = il2cpp_->System_List_GetCount(key_list);
  int count = std::min(burst_ui_count, key_count);
  for (int i = 0; i < count; i++) {
    void* burst_ui = il2cpp_->System_List_GetItem(burst_stack, i);
    void* key = il2cpp_->System_List_GetItem(key_list, i);

    void* hotkey_object = il2cpp_->NKCharacterBurstSkillUI_GetHotkeyObject(burst_ui);
    il2cpp_->UnityEngine_GameObject_SetActive(hotkey_object, true);

    void* hotkey_text = il2cpp_->NKCharacterBurstSkillUI_GetHotkeyText(burst_ui);
    il2cpp_->UnityEngine_UI_Text_SetText(hotkey_text, key);
  }
}

void NikkeGame::OnBurstChange(void* event) {
  TaskUtils::RunDelayed(0.01f, []() {
    if (instance_ != nullptr)
      instance_->RefreshSpotBurstUI();
  });
}

void NikkeGame::OnCharacterDead(void* event) {
  TaskUtils::RunDelayed(0.01f, []() {
    if (instance_ != nullptr)
      instance_->RefreshSpotBurstUI();
  });
}

std::vector<TouchCallerInfo> NikkeGame::GetTouchCallers() {
  std::vector<TouchCallerInfo> callers;

  void* is_down_method = il2cpp_->GetMethodPointer_TouchInputEvent_IsDown();
  if (is_down_method != nullptr) {
    callers.push_back({reinterpret_cast<intptr_t>(is_down_method), 512, 0});
  } else {
    LogError("nikke: cannot find TouchInputEvent.IsDown()");
  }

  void* get_input_pos_method =
      il2cpp_->GetMethodPointer_TouchInputEvent_GetInputScreenPosition();
  if (get_input_pos_method != nullptr) {
    callers.push_back(
        {reinterpret_cast<intptr_t>(get_input_pos_method), 512, 0});
  } else {
    LogError("nikke: cannot find TouchInputEvent.GetInputScreenPosition()");
  }

  void* is_pointer_over_ui_method =
      il2cpp_->GetMethodPointer_TouchInputEvent_IsPointerOverUIObject();
  if (is_pointer_over_ui_method != nullptr) {
    callers.push_back(
        {reinterpret_cast<intptr_t>(is_pointer_over_ui_method), 512, 0});
  } else {
    LogError("nikke: cannot find TouchInputEvent.IsPointerOverUIObject()");
  }

  return callers;
}

}  // namespace unideskinput
