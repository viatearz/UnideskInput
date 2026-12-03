#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::endfield {

enum class InputType {
  Keyboard = 0,
  Touch = 1,
  Controller = 2,
};

class EndfieldIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  using Il2CppRuntimeBase::Il2CppRuntimeBase;

  void DeviceInfo_SetPlatform(il2cpp::core::UnityEngine::RuntimePlatform value);
  void DeviceInfo_SetInputType(InputType value);
  InputType DeviceInfo_GetInputType();
};

}  // namespace il2cpp::endfield
