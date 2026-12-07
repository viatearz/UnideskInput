#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::azur_promilia {

enum class EAppPlatform {
  Standalone = 1,
  IOS = 4,
};

enum class EPlatform {
  Standalone = 1,
  IOS = 4,
};

enum class EUIStatus {
  None = 0,
  ReqOpen = 1,
  ReqClose = 2,
  PreOpen = 3,
  Opened = 4,
  Closed = 5,
  Hide = 6,
  Showed = 7,
  FirstOpen = 8,
};

class AzurPromiliaIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  using Il2CppRuntimeBase::Il2CppRuntimeBase;

  void* UnityEngine_GameObject_Find_UIRoot();
  void* UnityEngine_GameObject_GetComponent(void* instance, void* type);
  void* UnityEngine_InputSystem_GetDevice(const char* name_or_layout);
  void UnityEngine_InputSystem_RemoveDevice(void* device);
  void* UnityEngine_Transform_Find(void* instance, const char* name);
  int UnityEngine_Transform_GetChildCount(void* instance);
  il2cpp::core::UnityEngine::Vector3 UnityEngine_Transform_GetLocalPosition(void* instance);
  void UnityEngine_Transform_SetLocalPosition(void* instance, il2cpp::core::UnityEngine::Vector3 value);
  void AOTBehaviorOnPlatform_Execute(void* instance);
  void* AOTBehaviorOnPlatform_GetType();
  void AOTBehaviorOnPlatform_SetPlatform(EPlatform platform);
  void AppConfigManager_SetUIPlatformOverride(EAppPlatform new_value);
  void* InputManager_GetType();
  void* PageMainCity_GetTransHero(void* instance);
  void* PageMainCity_GetTransModuleQuickItemBarEntrance(void* instance);
  void* PageMainCity_GetTransScanning(void* instance);
  void RuntimeConfigurationManager_SetClientUiPlatformPc();
  void* UIManager_GetPage(void* p_name);
  void UIManager_RegisterEvent(EUIStatus event_type, void* func);
  void* VarList_GetString(void* instance, int index);
  void* GetMethodPointer_UnityEngine_Application_GetIsMobilePlatform();
  void* GetMethodPointer_AppConfigManager_GetIsMobilePlatformForUI();
  void* GetMethodPointer_DynamicAtlasManager_Initialize();
  void* GetMethodPointer_FingerCenter_GetAllFingersNoAlloc();
  void* GetMethodPointer_FingerCenter_GetFingerCount();
  void* GetMethodPointer_InputManager_GetIsEnableGamePad();
  void* GetMethodPointer_StandbyInputDetector_HasRecentInput();
  void* GetMethodPointer_VirtualCameraInputProvider_InitTouch();
};

}  // namespace il2cpp::azur_promilia
