#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::arknights {

class ArknightsIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  explicit ArknightsIl2CppRuntime(std::string unity_library_path);

  void DeviceInfoUtil_Set_Hotfix0_IsPCMode(void* func);
  void SDKHelper_Set_Hotfix0_IsU8ViewOpen(void* func);
  void SDKHelper_Set_Hotfix0_MaskSdkViewState(void* func);
  void SDKHelper_Set_Hotfix0_UnmaskSdkViewState(void* func);
  void* GetMethodPointer_TouchWrapper_GetTouch0();
  void* GetMethodPointer_TouchWrapper_GetTouchesFromInputTouches();
  void* GetMethodPointer_TouchInputController_Update();
  void* GetMethodPointer_TorappuTouchInputController_UpdateTouchInfo();
};

}  // namespace il2cpp::arknights
