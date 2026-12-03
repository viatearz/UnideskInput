#pragma once

#include "il2cpp/azur_promilia_runtime.h"

namespace unideskinput {

using il2cpp::azur_promilia::AzurPromiliaIl2CppRuntime;

// Some UI in the main city page is misaligned; this class fixes it.
class AzurPromiliaPageMainCity {
 public:
  explicit AzurPromiliaPageMainCity(AzurPromiliaIl2CppRuntime* il2cpp);
  ~AzurPromiliaPageMainCity() = default;
  AzurPromiliaPageMainCity(const AzurPromiliaPageMainCity&) = delete;
  AzurPromiliaPageMainCity& operator=(const AzurPromiliaPageMainCity&) = delete;

  void OnPageOpened(void* page);
  void OnPageClosed();

 private:
  bool IsPageReady(void* page);
  void ApplyLayoutFixes(void* page);
  void SetupHeroList(void* page);
  void SetupQuickItemBtn(void* page);
  void SetupScanningBtn(void* page);

  AzurPromiliaIl2CppRuntime* il2cpp_;
};

}  // namespace unideskinput
