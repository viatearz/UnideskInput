#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::genshin {

class GenshinIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  explicit GenshinIl2CppRuntime(std::string unity_library_path);

  bool CanResolveInternalCalls() const override;

  void* GetMethodPointer_UnityEngine_Application_GetPlatform();
  void* GetMethodPointer_UnityEngine_Input_GetKey();
  void* GetMethodPointer_Miscs_GetApplicationPlatform();
  void* GetMethodPointer_EasyTouch_Update();
  void* GetMethodPointer_ConfigVars_GetPlatformVar_disableKeyboard();
  void* GetMethodPointer_ConfigVars_GetPlatformVar_disableMouse();
};

}  // namespace il2cpp::genshin
