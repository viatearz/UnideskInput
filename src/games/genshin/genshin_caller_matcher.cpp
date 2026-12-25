#include "games/genshin/genshin_caller_matcher.h"

#include <cstdint>

#include "utils/log.h"

namespace unideskinput {

namespace {

// Controls the initial value of LayoutVersion
bool MatchesLayoutManagerLayoutVersionFunc(void* addr) {
  uint32_t* p = reinterpret_cast<uint32_t*>(addr);
  int matches = 0;
  for (int i = 0; i < 10; i++, p++) {
    uint32_t inst = *p;
    // CMP W0, #0xB
    if (inst == 0x71002C1F) {
      matches++;
    }
    // CMP W0, #0x19
    else if (inst == 0x7100641F) {
      matches++;
    }
    // CMP W0, #0x22
    else if (inst == 0x7100881F) {
      matches++;
    }
    // CMP W0, #0x23
    else if (inst == 0x71008C1F) {
      matches++;
    }
  }
  return matches == 4;
}

// Controls the initial value of InputDeviceType
bool MatchesInputManagerDeviceTypeFunc(void* addr) {
  uint32_t* p = reinterpret_cast<uint32_t*>(addr);
  int matches = 0;
  for (int i = 0; i < 10; i++, p++) {
    uint32_t inst = *p;
    // CMP W0, #0xB
    if (inst == 0x71002C1F) {
      matches++;
    }
    // CMP W0, #0x22
    else if (inst == 0x7100881F) {
      matches++;
    }
    // MOV X9, #0x602000000 (two instructions)
    else if (inst == 0xD2A04009) {
      matches++;
    } else if (inst == 0xF2C000C9) {
      matches++;
    }
  }
  return matches == 4;
}

// Controls which text is used for the dropdown option in the settings UI
bool MatchesSettingManagerDropdownBuilderFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);

  // Optional leading ADRP+ADD pairs
  while ((p[0] & 0x9F000000) == 0x90000000 &&  // ADRP
      (p[1] & 0xFF800000) == 0x91000000) {     // ADD (imm)
    p += 2;
  }

  if ((p[0] & 0xFFF8001F) != 0x37000000)  // TBNZ W0, #0, +...
    return false;

  // MOVZ W8,#imm; LDR X0,[X24,X8]
  if ((p[1] & 0xFFE0001F) == 0x52800008 &&  // MOVZ W8, #imm (ignore immediate)
      p[2] == 0xF8686B00) {                 // LDR X0, [X24, X8]
    return p[3] == 0x39433C08 &&            // LDRB W8, [X0, #0xCF]
        (p[4] & 0xFF00001F) == 0x34000008;  // CBZ W8, +...
  }

  // LDR X0,[X24,#imm]
  if ((p[1] & 0xFFC003FF) == 0xF9400300) {  // LDR X0, [X24, #imm]
    return p[2] == 0x39433C08 &&            // LDRB W8, [X0, #0xCF]
        (p[3] & 0xFF00001F) == 0x34000008;  // CBZ W8, +...
  }

  return false;
}

// Controls the selection callback of the dropdown option in the settings UI
bool MatchesSettingManagerDropdownCallbackFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);

  if ((p[0] & 0xFFF8001F) != 0x37000000)  // TBNZ W0, #0, +...
    return false;

  // MOVZ W8,#imm; LDR X0,[X22,X8]
  if ((p[1] & 0xFFE0001F) == 0x52800008 &&  // MOVZ W8, #imm (ignore immediate)
      p[2] == 0xF8686AC0) {                 // LDR X0, [X22, X8]
    return p[3] == 0x39433C08 &&            // LDRB W8, [X0, #0xCF]
        (p[4] & 0xFF00001F) == 0x34000008;  // CBZ W8, +...
  }

  // LDR X0,[X22/X23,#imm]
  uint32_t ldr = p[1];
  if ((ldr & 0xFFC003FF) == 0xF94002C0 ||   // LDR X0, [X22, #imm]
      (ldr & 0xFFC003FF) == 0xF94002E0) {   // LDR X0, [X23, #imm]
    return p[2] == 0x39433C08 &&            // LDRB W8, [X0, #0xCF]
        (p[3] & 0xFF00001F) == 0x34000008;  // CBZ W8, +...
  }

  return false;
}

// Controls whether hot-switching is supported
bool MatchesInputManagerHotSwitchGateFunc1(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x34000080 &&  // CBZ W0, +0x10
      p[1] == 0x94E62868 &&     // BL get_platform
      p[2] == 0x71002C1F &&     // CMP W0, #0xB
      p[3] == 0x54000301;       // B.NE +0x60
}

// Controls whether hot-switching automatically switches the input mode when a
// new input device is detected
bool MatchesInputManagerHotSwitchPollFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);

  bool test_ok = ((p[0] & 0xFFF8001F) == 0x37000000) ||  // TBNZ W0, #0, +...
      ((p[0] & 0xFF00001F) == 0x34000000);               // CBZ W0, +...

  return test_ok &&
      p[1] == 0x1E282120 &&                 // FCMP S9, S8
      p[2] == 0x1A9F57E2 &&                 // CSET W2, MI
      p[3] == 0xAA1303E0 &&                 // MOV X0, X19
      p[4] == 0xAA1603E1 &&                 // MOV X1, X22
      (p[5] & 0xFC000000) == 0x94000000 &&  // BL ...
      (p[6] & 0xFF00001F) == 0x34000000 &&  // CBZ W0, +...
      (p[7] & 0xFC000000) == 0x14000000;    // B +...
}

// Controls whether the gamepad UI layout uses the PC or mobile style:
//   MOV W8, W0; MOV W9, #1; LSL X8, X9, X8; MOV X9, #0x900; MOVK X9, #0x8, LSL #32
bool MatchesLayoutManagerMobileJoypadFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x2A0003E8 && p[1] == 0x52800029 && p[2] == 0x9AC82128 &&
      p[3] == 0xD2812009 && p[4] == 0xF2C00109;
}

// Controls whether hot-switching is supported:
//   CMP W0, #2; B.NE +0x14; MOV W0, #1; LDP X29, X30, [SP, #0x10]; LDP X20, X19, [SP], #0x20; RET; BL ...; CMP W0, #0xB
bool MatchesInputManagerHotSwitchGateFunc2(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x7100081F && p[1] == 0x540000A1 && p[2] == 0x52800020 &&
      p[3] == 0xA9417BFD && p[5] == 0xD65F03C0 && p[7] == 0x71002C1F;
}

// Controls whether the UI layout needs to refresh when the input device changes:
//   CMP W0, #7; B.EQ +0xC; CMP W0, #2; B.NE +0x2C; LDR X8, [X19]; ...; LDR X8, [X8, X9]; CBZ X8, ...
bool MatchesMultiPlatformUICheckFunc(void* addr) {
  const uint32_t* p = reinterpret_cast<const uint32_t*>(addr);
  return p[0] == 0x71001C1F && p[1] == 0x54000060 && p[2] == 0x7100081F &&
      p[3] == 0x54000161 && p[4] == 0xF9400268 && p[6] == 0xF8696908 &&
      p[7] == 0xB4000248;
}

}  // namespace

bool IsPcPlatformCaller_MiscsGetApplicationPlatform(void* addr) {
  static void* layout_version_caller = nullptr;

  if (addr != nullptr && addr == layout_version_caller) {
    return true;
  }

  if (layout_version_caller == nullptr && MatchesLayoutManagerLayoutVersionFunc(addr)) {
    layout_version_caller = addr;
    LogInfo("genshin: matched LayoutManager layout version initializer");
    return true;
  }

  return false;
}

bool IsPcPlatformCaller_ApplicationGetPlatform(void* addr) {
  static void* input_device_type_caller = nullptr;
  static void* layout_mobile_joypad_caller = nullptr;
  static void* input_hotswitch_gate_caller = nullptr;
  static void* multi_platform_ui_caller = nullptr;

  if (addr != nullptr &&
      (addr == input_device_type_caller ||
          addr == layout_mobile_joypad_caller ||
          addr == input_hotswitch_gate_caller ||
          addr == multi_platform_ui_caller)) {
    return true;
  }

  if (input_device_type_caller == nullptr && MatchesInputManagerDeviceTypeFunc(addr)) {
    input_device_type_caller = addr;
    LogInfo("genshin: matched InputManager device type initializer");
    return true;
  }
  if (layout_mobile_joypad_caller == nullptr && MatchesLayoutManagerMobileJoypadFunc(addr)) {
    layout_mobile_joypad_caller = addr;
    LogInfo("genshin: matched LayoutManager mobile joypad check");
    return true;
  }
  if (input_hotswitch_gate_caller == nullptr && MatchesInputManagerHotSwitchGateFunc2(addr)) {
    input_hotswitch_gate_caller = addr;
    LogInfo("genshin: matched InputManager hot-switch gate (Part-2)");
    return true;
  }
  if (multi_platform_ui_caller == nullptr && MatchesMultiPlatformUICheckFunc(addr)) {
    multi_platform_ui_caller = addr;
    LogInfo("genshin: matched MonoMultiPlatformUI PC check");
    return true;
  }

  return false;
}

bool IsPcPlatformCaller_ApplicationIsMobilePlatform(void* addr) {
  static void* setting_dropdown_builder_caller = nullptr;
  static void* setting_dropdown_callback_caller = nullptr;
  static void* input_hotswitch_gate_caller = nullptr;
  static void* input_hotswitch_poll_caller_1 = nullptr;
  static void* input_hotswitch_poll_caller_2 = nullptr;

  if (addr != nullptr &&
      (addr == setting_dropdown_builder_caller ||
          addr == setting_dropdown_callback_caller ||
          addr == input_hotswitch_gate_caller ||
          addr == input_hotswitch_poll_caller_1 ||
          addr == input_hotswitch_poll_caller_2)) {
    return true;
  }

  if (setting_dropdown_builder_caller == nullptr && MatchesSettingManagerDropdownBuilderFunc(addr)) {
    setting_dropdown_builder_caller = addr;
    LogInfo("genshin: matched SettingManager dropdown builder");
    return true;
  }
  if (setting_dropdown_callback_caller == nullptr && MatchesSettingManagerDropdownCallbackFunc(addr)) {
    setting_dropdown_callback_caller = addr;
    LogInfo("genshin: matched SettingManager dropdown callback");
    return true;
  }
  if (input_hotswitch_gate_caller == nullptr && MatchesInputManagerHotSwitchGateFunc1(addr)) {
    input_hotswitch_gate_caller = addr;
    LogInfo("genshin: matched InputManager hot-switch gate (Part-1)");
    return true;
  }
  if (input_hotswitch_poll_caller_1 == nullptr && MatchesInputManagerHotSwitchPollFunc(addr)) {
    input_hotswitch_poll_caller_1 = addr;
    LogInfo("genshin: matched InputManager hot-switch poller (Part-1)");
    return true;
  }
  if (input_hotswitch_poll_caller_2 == nullptr && MatchesInputManagerHotSwitchPollFunc(addr)) {
    input_hotswitch_poll_caller_2 = addr;
    LogInfo("genshin: matched InputManager hot-switch poller (Part-2)");
    return true;
  }

  return false;
}

}  // namespace unideskinput
