#include "games/azur_promilia/azur_promilia_game.h"

#include <cstring>
#include <string>

#include "games/azur_promilia/azur_promilia_page_main_city.h"
#include "input/input_manager.h"
#include "utils/aarch64.h"
#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"
#include "utils/task_utils.h"

using il2cpp::azur_promilia::EAppPlatform;
using il2cpp::azur_promilia::EPlatform;
using il2cpp::azur_promilia::EUIStatus;

namespace unideskinput {

AzurPromiliaGame* AzurPromiliaGame::instance_ = nullptr;

AzurPromiliaGame::AzurPromiliaGame() {
  SetStartupDelay(0.0f);
  SetIl2CppRuntime(
      std::make_unique<AzurPromiliaIl2CppRuntime>(GetUnityLibraryPath()));
  il2cpp_ = GetIl2CppRuntime<AzurPromiliaIl2CppRuntime>();
  page_main_city_ = std::make_unique<AzurPromiliaPageMainCity>(il2cpp_);
  instance_ = this;
}

bool AzurPromiliaGame::MatchesBundleId(const char* bundle_id) {
  return strcmp(bundle_id, "com.manjuu.promilia.ios") == 0 ||
      strcmp(bundle_id, "com.jimi.azurpromilia") == 0 ||
      strcmp(bundle_id, "com.nexon.azurpromilia") == 0 ||
      strcmp(bundle_id, "com.Yostar.AzurpromiliaJP") == 0;
}

void AzurPromiliaGame::InitializeInput() {
  bool has_keyboard = true;
  while (has_keyboard) {
    void* keyboard = il2cpp_->UnityEngine_InputSystem_GetDevice("Keyboard");
    if (keyboard != nullptr) {
      il2cpp_->UnityEngine_InputSystem_RemoveDevice(keyboard);
      LogInfo("azur_promilia: existing keyboard instance removed");
    } else {
      has_keyboard = false;
    }
  }

  InputConfiguration configuration;
  configuration.enable_input_system_input = true;
  configuration.enable_legacy_input = true;
  configuration.resolution_may_change = true;
  InputManager::GetInstance().Initialize(il2cpp_, configuration);
}

void AzurPromiliaGame::InitializePCMode() {
  il2cpp_->RuntimeConfigurationManager_SetClientUiPlatformPc();
  RefreshAOTBehaviorOnPlatform();
  WaitAssembliesAndSetup();
}

void AzurPromiliaGame::RefreshAOTBehaviorOnPlatform() {
  auto condition = [this]() {
    return il2cpp_->UnityEngine_GameObject_Find_UIRoot() != nullptr;
  };

  auto callback = [this]() {
    void* ui_root = il2cpp_->UnityEngine_GameObject_Find_UIRoot();
    void* type = il2cpp_->AOTBehaviorOnPlatform_GetType();
    void* bev = il2cpp_->UnityEngine_GameObject_GetComponent(ui_root, type);
    if (bev != nullptr) {
      il2cpp_->AOTBehaviorOnPlatform_SetPlatform(EPlatform::Standalone);
      il2cpp_->AOTBehaviorOnPlatform_Execute(bev);
      LogInfo("azur_promilia: AOTBehaviorOnPlatform refreshed");
    } else {
      LogError("azur_promilia: cannot get AOTBehaviorOnPlatform from UI Root");
    }
  };

  TaskUtils::WaitUntil(1.0f, condition, callback);
}

void AzurPromiliaGame::WaitAssembliesAndSetup() {
  auto condition = [this]() {
    return il2cpp_->InputManager_GetType() != nullptr;
  };

  auto callback = [this]() {
    SetupDynamicAtlasPadding();
    SetupCameraMovement();
    SetupMouseDragAndScroll();
    DisableStandbyDetector();
    RegisterUIEvents();
    LogInfo("azur_promilia: pc mode setup complete");
  };

  TaskUtils::WaitUntil(0.1f, condition, callback);
}

void AzurPromiliaGame::SetupDynamicAtlasPadding() {
  void* func = il2cpp_->GetMethodPointer_DynamicAtlasManager_Initialize();
  if (func == nullptr) {
    return;
  }
  void* target = il2cpp_->GetMethodPointer_AppConfigManager_GetIsMobilePlatformForUI();
  if (target == nullptr) {
    return;
  }
  void* bl = AssembleUtils::FindFirstBL(func, target, 128);
  if (bl == nullptr) {
    LogError("azur_promilia: cannot find AppConfigManager.IsMobilePlatformForUI in DynamicAtlasManager.Initialize()");
    return;
  }
  uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
  MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));
}

void AzurPromiliaGame::SetupCameraMovement() {
  void* func = il2cpp_->GetMethodPointer_VirtualCameraInputProvider_InitTouch();
  if (func == nullptr) {
    return;
  }
  void* target = il2cpp_->GetMethodPointer_UnityEngine_Application_GetIsMobilePlatform();
  if (target == nullptr) {
    return;
  }
  void* bl = AssembleUtils::FindFirstBL(func, target, 256);
  if (bl != nullptr) {
    uint8_t instruction[] = {0x00, 0x00, 0x80, 0xD2};  // MOV X0, #0
    MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));

    void* next = reinterpret_cast<void*>(reinterpret_cast<uint32_t*>(bl) + 1);
    void* bl2 = AssembleUtils::FindFirstBL(next, target, 256);
    if (bl2 != nullptr) {
      MemoryUtils::WriteMemory(bl2, instruction, sizeof(instruction));
    }
  } else {
    LogError("azur_promilia: cannot find Application.isMobilePlatform in VirtualCameraInputProvider.InitTouch()");
  }
}

void AzurPromiliaGame::SetupMouseDragAndScroll() {
  PatchGetAllFingersNoAlloc();
  PatchGetFingerCount();
}

void AzurPromiliaGame::PatchGetAllFingersNoAlloc() {
  void* func = il2cpp_->GetMethodPointer_FingerCenter_GetAllFingersNoAlloc();
  if (func == nullptr) {
    return;
  }
  void* target = il2cpp_->GetMethodPointer_InputManager_GetIsEnableGamePad();
  if (target == nullptr) {
    return;
  }
  void* bl = AssembleUtils::FindFirstBL(func, target, 100);
  if (bl != nullptr) {
    uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
    MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));

    void* next = reinterpret_cast<void*>(reinterpret_cast<uint32_t*>(bl) + 1);
    void* bl2 = AssembleUtils::FindFirstBL(next, target, 100);
    if (bl2 != nullptr) {
      MemoryUtils::WriteMemory(bl2, instruction, sizeof(instruction));
    }
  } else {
    LogInfo("azur_promilia: cannot find InputManager.IsEnableGamePad in FingerCenter.GetAllFingersNoAlloc(), try alternative solution");

    uint32_t* p = reinterpret_cast<uint32_t*>(func);
    p++;
    while (!aarch64::IsStpPreIndex(*p)) {
      // MOV X0, #0; BL IsEnableGamePad
      if (*p == 0xD2800000 && aarch64::IsBl(*(p + 1))) {
        uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
        MemoryUtils::WriteMemory(p + 1, instruction, sizeof(instruction));
      }
      p++;
    }
  }
}

void AzurPromiliaGame::PatchGetFingerCount() {
  void* func = il2cpp_->GetMethodPointer_FingerCenter_GetFingerCount();
  if (func == nullptr) {
    return;
  }
  void* target = il2cpp_->GetMethodPointer_InputManager_GetIsEnableGamePad();
  if (target == nullptr) {
    return;
  }
  void* bl = AssembleUtils::FindFirstBL(func, target, 100);
  if (bl != nullptr) {
    uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
    MemoryUtils::WriteMemory(bl, instruction, sizeof(instruction));

    void* next = reinterpret_cast<void*>(reinterpret_cast<uint32_t*>(bl) + 1);
    void* bl2 = AssembleUtils::FindFirstBL(next, target, 100);
    if (bl2 != nullptr) {
      MemoryUtils::WriteMemory(bl2, instruction, sizeof(instruction));
    }
  } else {
    LogInfo("azur_promilia: cannot find InputManager.IsEnableGamePad in FingerCenter.GetFingerCount(), try alternative solution");

    uint32_t* p = reinterpret_cast<uint32_t*>(func);
    p++;
    while (!aarch64::IsStpPreIndex(*p)) {
      // MOV X0, #0; BL IsEnableGamePad
      if (*p == 0xD2800000 && aarch64::IsBl(*(p + 1))) {
        uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2};  // MOV X0, #1
        MemoryUtils::WriteMemory(p + 1, instruction, sizeof(instruction));
      }
      p++;
    }
  }
}

void AzurPromiliaGame::DisableStandbyDetector() {
  void* func = il2cpp_->GetMethodPointer_StandbyInputDetector_HasRecentInput();
  if (func == nullptr) {
    return;
  }
  uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6};  // return true
  MemoryUtils::WriteMemory(func, instruction, sizeof(instruction));
}

void AzurPromiliaGame::RegisterUIEvents() {
  TaskUtils::RunDelayed(1.0f, [this]() {
    il2cpp_->UIManager_RegisterEvent(EUIStatus::ReqOpen, reinterpret_cast<void*>(&AzurPromiliaGame::OnPageReqOpen));
    il2cpp_->UIManager_RegisterEvent(EUIStatus::Opened, reinterpret_cast<void*>(&AzurPromiliaGame::OnPageOpened));
    il2cpp_->UIManager_RegisterEvent(EUIStatus::Closed, reinterpret_cast<void*>(&AzurPromiliaGame::OnPageClosed));
  });
}

namespace {

// Some pages request assets that only exist on the PC platform, which leaves
// them black or impossible to open. We switch back to the iOS platform for
// those pages: OverrideDuringCreation switches while the page is created and
// restores Standalone once the page exists, while OverrideForLifetime keeps
// iOS until the page closes.
enum class PagePlatformMode {
  OverrideDuringCreation,
  OverrideForLifetime,
};

struct PagePlatformOverride {
  const char* page_name;
  PagePlatformMode mode;
};

constexpr PagePlatformOverride kPagePlatformOverrides[] = {
    {"pageFormationMain", PagePlatformMode::OverrideDuringCreation},
    {"pageWearPet", PagePlatformMode::OverrideDuringCreation},
    {"pagePetSkin", PagePlatformMode::OverrideDuringCreation},
    {"pageGachaShow", PagePlatformMode::OverrideDuringCreation},
    {"pageEntrustDungeonSettlement", PagePlatformMode::OverrideDuringCreation},
    {"pageAbbysDungeonSettlement", PagePlatformMode::OverrideDuringCreation},
    {"pageActivityNDaySign", PagePlatformMode::OverrideDuringCreation},
    {"pageHero", PagePlatformMode::OverrideForLifetime},
    {"pagePet", PagePlatformMode::OverrideForLifetime},
};

std::string PageNameToString(AzurPromiliaIl2CppRuntime* il2cpp, void* page_name) {
  if (page_name == nullptr) {
    return std::string();
  }
  const char16_t* chars = il2cpp->Il2CppString_GetChars(page_name);
  const int length = il2cpp->Il2CppString_GetLength(page_name);
  std::string name;
  for (int i = 0; i < length; i++) {
    name.push_back(chars[i] & 0xFF);
  }
  return name;
}

const PagePlatformOverride* FindPagePlatformOverride(const std::string& page_name) {
  for (const PagePlatformOverride& override_entry : kPagePlatformOverrides) {
    if (page_name == override_entry.page_name) {
      return &override_entry;
    }
  }
  return nullptr;
}

}  // namespace

void AzurPromiliaGame::OnPageReqOpen(int id, void* varlist) {
  if (instance_ == nullptr) {
    return;
  }

  void* raw_page_name = instance_->il2cpp_->VarList_GetString(varlist, 0);
  const std::string page_name = PageNameToString(instance_->il2cpp_, raw_page_name);
  if (FindPagePlatformOverride(page_name) != nullptr) {
    instance_->il2cpp_->AppConfigManager_SetUIPlatformOverride(EAppPlatform::IOS);
  }
}

void AzurPromiliaGame::OnPageOpened(int id, void* varlist) {
  if (instance_ == nullptr) {
    return;
  }

  void* raw_page_name = instance_->il2cpp_->VarList_GetString(varlist, 0);
  const std::string page_name = PageNameToString(instance_->il2cpp_, raw_page_name);
  const PagePlatformOverride* override_entry = FindPagePlatformOverride(page_name);
  if (override_entry != nullptr &&
      override_entry->mode == PagePlatformMode::OverrideDuringCreation) {
    instance_->il2cpp_->AppConfigManager_SetUIPlatformOverride(EAppPlatform::Standalone);
  }

  if (page_name == "pageMainCity") {
    instance_->page_main_city_->OnPageOpened(
        instance_->il2cpp_->UIManager_GetPage(raw_page_name));
  }
}

void AzurPromiliaGame::OnPageClosed(int id, void* varlist) {
  if (instance_ == nullptr) {
    return;
  }

  void* raw_page_name = instance_->il2cpp_->VarList_GetString(varlist, 0);
  const std::string page_name = PageNameToString(instance_->il2cpp_, raw_page_name);
  const PagePlatformOverride* override_entry = FindPagePlatformOverride(page_name);
  if (override_entry != nullptr &&
      override_entry->mode == PagePlatformMode::OverrideForLifetime) {
    instance_->il2cpp_->AppConfigManager_SetUIPlatformOverride(EAppPlatform::Standalone);
  }

  if (page_name == "pageMainCity") {
    instance_->page_main_city_->OnPageClosed();
  }
}

}  // namespace unideskinput
