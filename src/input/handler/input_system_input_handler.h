#pragma once

#include "il2cpp/il2cpp_runtime.h"
#include "input/handler/input_handler.h"

namespace unideskinput {

using Il2CppRuntime = il2cpp::core::Il2CppRuntime;
namespace UnityEngine = il2cpp::core::UnityEngine;

class InputSystemInputHandler : public InputHandler {
 public:
  InputSystemInputHandler(Il2CppRuntime* il2cpp);
  ~InputSystemInputHandler() = default;
  void SetKey(KeyCode keycode, bool pressed);
  void SetMouseButton(int button, bool pressed);
  void SetMousePosition(float x, float y);
  void SetMouseMoveDelta(float x, float y);
  void SetMouseScrollDelta(float x, float y);

 private:
  void QueueKeyboardEvent();
  void QueueMouseEvent();

  Il2CppRuntime* il2cpp_;
  void* mouse_ = nullptr;
  void* keyboard_ = nullptr;
  UnityEngine::MouseState mouse_state_{};
  UnityEngine::KeyboardState keyboard_state_{};
  bool mouse_position_inited_ = false;
};

}  // namespace unideskinput
