#include "games/genshin/genshin_legacy_input_handler.h"

#include <cstring>

#include "utils/assemble_utils.h"
#include "utils/log.h"
#include "utils/memory_utils.h"

namespace unideskinput {

namespace {

// size=0x20
struct UnityString {
  void* long_str;
  char short_str[16];
  uint64_t length;
};

// size=0xB8
struct UnityAxisState {
  UnityString name;  // 0x0
  uint8_t gap0[0x8];  // 0x20
  uint32_t hash;  // 0x28
  uint8_t gap1[0x80];  // 0x2C
  float value;  // 0xAC
  uint8_t gap2[0x8];  // 0xB0
};

struct UnityInputState {
  uint8_t gap0[0x40];  // 0x0
  UnityAxisState* axis_states;  // 0x40
  uint8_t gap1[0x8];  // 0x48
  uint64_t axis_count;  // 0x50
  uint8_t gap2[0x10];  // 0x58
  uint32_t* is_pressed;  // 0x68
  uint8_t gap3[0x18];  // 0x70
  uint32_t* was_pressed_this_frame;  // 0x88
  uint8_t gap4[0x18];  // 0x90
  uint32_t* was_released_this_frame;  // 0xA8
  uint8_t gap5[0x10];  // 0xB0
  float mouse_sensitivity[2];  // 0xC0
  float mouse_scroll_delta[2];  // 0xC8
  float mouse_position[2];  // 0xD0

  void SetKeyState(int keycode, bool pressed) {
    const int slot_index = keycode / 32;
    const int bit_index = keycode % 32;
    const uint32_t mask = 1 << bit_index;

    bool last_was_pressed = is_pressed[slot_index] & mask;
    if (pressed) {
      if (!last_was_pressed) {
        was_pressed_this_frame[slot_index] |= mask;
      }
      is_pressed[slot_index] |= mask;
    } else {
      if (last_was_pressed) {
        was_released_this_frame[slot_index] |= mask;
      }
      is_pressed[slot_index] &= ~mask;
    }
  }
};

bool StringEquals(UnityString* ustr, const char* target) {
  if (ustr == nullptr) {
    return false;
  }
  size_t length = strlen(target);
  if (ustr->length != length) {
    return false;
  }
  const char* uchars = reinterpret_cast<const char*>(ustr->long_str);
  if (uchars == nullptr) {
    uchars = ustr->short_str;
  }
  for (int i = 0; i < length; i++) {
    if (uchars[i] != target[i]) {
      return false;
    }
  }
  return true;
}

}  // namespace

const char* GenshinLegacyInputHandler::kMouseXName = "MouseAxis1";
const char* GenshinLegacyInputHandler::kMouseYName = "MouseAxis2";
const uint32_t GenshinLegacyInputHandler::kMouseXHash = 0xde71c6ac;  // fnv1a_32("MouseAxis1")
const uint32_t GenshinLegacyInputHandler::kMouseYHash = 0xe171cb65;  // fnv1a_32("MouseAxis2")

GenshinLegacyInputHandler::GenshinLegacyInputHandler(
    GenshinIl2CppRuntime* il2cpp)
    : il2cpp_(il2cpp) {
  void* get_key_method = il2cpp_->GetMethodPointer_UnityEngine_Input_GetKey();
  if (get_key_method != nullptr) {
    void* func = get_key_method;
    func = AssembleUtils::SkipIndirectCalls(func);
    func = AssembleUtils::FindFirstBLTarget(func);
    get_unity_input_state_ = func;
  } else {
    LogError("genshin: cannot find Input.GetKey()");
  }

  void* mouse_present_method = il2cpp_->GetMethodPointer_UnityEngine_Input_GetMousePresent();
  if (mouse_present_method != nullptr) {
    uint8_t instruction[] = {0x20, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6};  // return true
    MemoryUtils::WriteMemory(mouse_present_method, instruction, sizeof(instruction));
  } else {
    LogError("genshin: cannot find Input.getMousePresent()");
  }
}

void GenshinLegacyInputHandler::SetKey(KeyCode keycode, bool pressed) {
  UnityInputState* input_state = reinterpret_cast<UnityInputState*>(GetUnityInputState());
  if (input_state != nullptr) {
    input_state->SetKeyState(static_cast<int>(keycode), pressed);
  }
}

void GenshinLegacyInputHandler::SetMouseButton(int button, bool pressed) {
  UnityInputState* input_state = reinterpret_cast<UnityInputState*>(GetUnityInputState());
  if (input_state != nullptr) {
    input_state->SetKeyState(static_cast<int>(KeyCode::Mouse0) + button, pressed);
  }
}

void GenshinLegacyInputHandler::SetMousePosition(float x, float y) {
  UnityInputState* input_state = reinterpret_cast<UnityInputState*>(GetUnityInputState());
  if (input_state != nullptr) {
    input_state->mouse_position[0] = x;
    input_state->mouse_position[1] = y;
  }
}

void GenshinLegacyInputHandler::SetMouseMoveDelta(float x, float y) {
  UnityInputState* input_state = reinterpret_cast<UnityInputState*>(GetUnityInputState());
  if (input_state != nullptr) {
    input_state->mouse_sensitivity[0] = 1.0f;
    input_state->mouse_sensitivity[1] = 1.0f;

    for (int i = 0; i < input_state->axis_count; i++) {
      UnityAxisState* axis_state = &input_state->axis_states[i];
      if (axis_state->hash == kMouseXHash && StringEquals(&axis_state->name, kMouseXName)) {
        axis_state->value = x;
      } else if (axis_state->hash == kMouseYHash && StringEquals(&axis_state->name, kMouseYName)) {
        axis_state->value = y;
      }
    }
  }
}

void GenshinLegacyInputHandler::SetMouseScrollDelta(float x, float y) {
  UnityInputState* input_state = reinterpret_cast<UnityInputState*>(GetUnityInputState());
  if (input_state != nullptr) {
    input_state->mouse_scroll_delta[0] = x;
    input_state->mouse_scroll_delta[1] = y;
  }
}

void* GenshinLegacyInputHandler::GetUnityInputState() {
  auto func = reinterpret_cast<UnityInputState* (*)()>(get_unity_input_state_);
  return func != nullptr ? func() : nullptr;
}

}  // namespace unideskinput
