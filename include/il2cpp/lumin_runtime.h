#pragma once

#include "il2cpp_runtime.h"

namespace il2cpp::lumin {

class LuminIl2CppRuntime : public il2cpp::core::Il2CppRuntimeBase {
 public:
  using Il2CppRuntimeBase::Il2CppRuntimeBase;

  void* GameLoader_GetType();
  void GameLoader_SetIsPCMode(bool value);
  void GameLoader_SetNeedHideCursor(bool value);
};

}  // namespace il2cpp::lumin
