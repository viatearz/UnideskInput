#include "games/azur_promilia/azur_promilia_page_main_city.h"

#include <cmath>

#include "utils/log.h"
#include "utils/task_utils.h"

using il2cpp::core::UnityEngine::Vector3;

namespace unideskinput {

namespace {

constexpr const char* kCheckPageReadyTask = "check_page_ready";
constexpr const char* kCheckScanningBtnTask = "check_scanning_btn";

}  // namespace

AzurPromiliaPageMainCity::AzurPromiliaPageMainCity(AzurPromiliaIl2CppRuntime* il2cpp)
    : il2cpp_(il2cpp) {
}

void AzurPromiliaPageMainCity::OnPageOpened(void* page) {
  if (page == nullptr) {
    LogError("azur_promilia: PageMainCity is null");
    return;
  }

  TaskUtils::RunRepeatedTask(kCheckPageReadyTask, 0.1f, [this, page]() {
    if (!IsPageReady(page)) {
      return;
    }

    TaskUtils::CancelTask(kCheckPageReadyTask);

    TaskUtils::RunDelayed(0.5f, [this, page]() {
      ApplyLayoutFixes(page);
    });
  });
}

void AzurPromiliaPageMainCity::OnPageClosed() {
  TaskUtils::CancelTask(kCheckPageReadyTask);
  TaskUtils::CancelTask(kCheckScanningBtnTask);
}

bool AzurPromiliaPageMainCity::IsPageReady(void* page) {
    void* trans_hero = il2cpp_->PageMainCity_GetTransHero(page);
    int child_count = trans_hero != nullptr ? il2cpp_->UnityEngine_Transform_GetChildCount(trans_hero) : 0;
    if (child_count == 0) return false;

    void* trans_quick_item = il2cpp_->PageMainCity_GetTransModuleQuickItemBarEntrance(page);
    child_count = trans_quick_item != nullptr ? il2cpp_->UnityEngine_Transform_GetChildCount(trans_quick_item) : 0;
    if (child_count == 0) return false;

    void* trans_scanning = il2cpp_->PageMainCity_GetTransScanning(page);
    child_count = trans_scanning != nullptr ? il2cpp_->UnityEngine_Transform_GetChildCount(trans_scanning) : 0;
    if (child_count == 0) return false;

    return true;
}

void AzurPromiliaPageMainCity::ApplyLayoutFixes(void* page) {
  SetupHeroList(page);
  SetupQuickItemBtn(page);
  SetupScanningBtn(page);
}

void AzurPromiliaPageMainCity::SetupHeroList(void* page) {
  void* transform = il2cpp_->PageMainCity_GetTransHero(page);
  if (transform == nullptr) {
    LogError("azur_promilia: PageMainCity.transHero is null");
    return;
  }

  Vector3 local_pos = il2cpp_->UnityEngine_Transform_GetLocalPosition(transform);
  local_pos.y += 100.0f;
  il2cpp_->UnityEngine_Transform_SetLocalPosition(transform, local_pos);

  void* btn_formation =
      il2cpp_->UnityEngine_Transform_Find(transform, "moduleMainPlayer(Clone)/nodeBtnFormation");
  if (btn_formation == nullptr) {
    LogError("azur_promilia: cannot find nodeBtnFormation");
    return;
  }

  local_pos = il2cpp_->UnityEngine_Transform_GetLocalPosition(btn_formation);
  local_pos.y += 150.0f;
  il2cpp_->UnityEngine_Transform_SetLocalPosition(btn_formation, local_pos);

  void* shortcut_key = il2cpp_->UnityEngine_Transform_Find(btn_formation, "btnFormation/clickArea/bg/module_key");
  if (shortcut_key != nullptr) {
    il2cpp_->UnityEngine_Transform_SetLocalPosition(shortcut_key, Vector3{-192.0f, -2.0f, 0.0f});
  }

  void* txt_formation = il2cpp_->UnityEngine_Transform_Find(btn_formation, "btnFormation/clickArea/bg/txt_name");
  if (txt_formation != nullptr) {
    il2cpp_->UnityEngine_Transform_SetLocalPosition(txt_formation, Vector3{-145.0f, -2.0f, 0.0f});
  }
}

void AzurPromiliaPageMainCity::SetupQuickItemBtn(void* page) {
  void* transform = il2cpp_->PageMainCity_GetTransModuleQuickItemBarEntrance(page);
  if (transform == nullptr) {
    LogError("azur_promilia: PageMainCity.transModuleQuickItemBarEntrance is null");
    return;
  }

  void* btn_root =
      il2cpp_->UnityEngine_Transform_Find(transform, "moduleQuickItemBarEntrance(Clone)");
  if (btn_root != nullptr) {
    Vector3 local_pos = il2cpp_->UnityEngine_Transform_GetLocalPosition(btn_root);
    local_pos.x = -580.0f;
    il2cpp_->UnityEngine_Transform_SetLocalPosition(btn_root, local_pos);
  }
}

void AzurPromiliaPageMainCity::SetupScanningBtn(void* page) {
  void* transform = il2cpp_->PageMainCity_GetTransScanning(page);
  if (transform == nullptr) {
    LogError("azur_promilia: PageMainCity.transScanning is null");
    return;
  }

  void* btn_root = il2cpp_->UnityEngine_Transform_Find(transform, "moduleScanning(Clone)");
  if (btn_root != nullptr) {
    // The page keeps repositioning the button, so put it back when it moves.
    TaskUtils::RunRepeatedTask(kCheckScanningBtnTask, 1.0f, [this, btn_root]() {
      Vector3 local_pos = il2cpp_->UnityEngine_Transform_GetLocalPosition(btn_root);
      if (fabs(local_pos.y - 12.0f) > 0.000001f) {
        il2cpp_->UnityEngine_Transform_SetLocalPosition(btn_root, Vector3{-5.0f, 12.0f, 0.0f});
      }
    });
  }

  void* shortcut_key = il2cpp_->UnityEngine_Transform_Find(
      transform, "moduleScanning(Clone)/moduleScanningContent/partShortKey(Clone)");
  if (shortcut_key != nullptr) {
    il2cpp_->UnityEngine_Transform_SetLocalPosition(shortcut_key, Vector3{5.0f, -45.0f, 0.0f});
  }
}

}  // namespace unideskinput
