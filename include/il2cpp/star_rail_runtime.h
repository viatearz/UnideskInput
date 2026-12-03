#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::star_rail {

class StarRailIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  explicit StarRailIl2CppRuntime(std::string unity_library_path);

  void* GlobalVars_GetInControlInputModule();
  bool InControlInputModule_IsShowSDKUI(void* instance);
  void* GetMethodPointer_AppUtils_IsWindowsPlatform();
  void* GetMethodPointer_AppUtils_IsApplePlatform();
  void* GetMethodPointer_AppUtils_IsMobilePlatform();
  void* GetMethodPointer_AppUtils_IsMobileOrCloudMobilePlatform();
  void* GetMethodPointer_UIUtils_IsPCMode();
  void* GetMethodPointer_MouseInputController_ForceShowCursor();
  void* GetMethodPointer_MouseInputController_ForceShowCursorBySDKUI();
  void* GetMethodPointer_MouseInputController_ShowCursor();
  void* GetMethodPointer_MouseInputController_HideCursor();
  void* GetMethodPointer_MouseInputController_GetUseCursorMode();
  void* GetMethodPointer_InControlInputModule_Process();
  void* GetMethodPointer_InControlInputModule_ProcessTouchEvents();
  void* GetMethodPointer_InControlInputModule_ProcessMouseEvent();
  void* GetMethodPointer_InControlActionsManager_Init();
  void* GetMethodPointer_MonoInControlEvent_Update();
  void* GetMethodPointer_CustomButton_CanHover();
  void* GetMethodPointer_EasyTouch_Update();
};

}  // namespace il2cpp::star_rail
