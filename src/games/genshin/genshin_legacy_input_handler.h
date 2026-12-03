#pragma once

#include <cstdint>

#include "il2cpp/genshin_runtime.h"
#include "input/handler/input_handler.h"

namespace unideskinput {

using GenshinIl2CppRuntime = il2cpp::genshin::GenshinIl2CppRuntime;

class GenshinLegacyInputHandler : public InputHandler {
 public:
  explicit GenshinLegacyInputHandler(GenshinIl2CppRuntime* il2cpp);
  ~GenshinLegacyInputHandler() = default;
  void SetKey(KeyCode keycode, bool pressed);
  void SetMouseButton(int button, bool pressed);
  void SetMousePosition(float x, float y);
  void SetMouseMoveDelta(float x, float y);
  void SetMouseScrollDelta(float x, float y);

 private:
  void* GetUnityInputState();

  GenshinIl2CppRuntime* il2cpp_;
  static const char* kMouseXName;
  static const char* kMouseYName;
  static const uint32_t kMouseXHash;
  static const uint32_t kMouseYHash;
  void* get_unity_input_state_ = nullptr;
};

}  // namespace unideskinput
