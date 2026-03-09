# Bluepad32 Bluetooth Gamepad Support

This branch adds Bluetooth gamepad support to RC_Engine_Sound_ESP32 using the Bluepad32 library.

## Supported Controllers

- PlayStation 4 (PS4)
- PlayStation 5 (PS5)
- Xbox One / Xbox Series X|S
- Nintendo Switch Pro Controller
- Generic Bluetooth gamepads

## Quick Start

### 1. Installation

The `platformio.ini` has been updated to include the Bluepad32 library. Just build the project and it will be downloaded automatically.

### 2. Configuration

In `src/2_Remote.h`:

```cpp
// Enable Bluepad32 communication
#define BLUEPAD32_COMMUNICATION

// Select the Bluepad32 gamepad profile
#define BLUEPAD32_GAMEPAD
```

Disable all other communication modes (SBUS, IBUS, PWM, PPM).

### 3. Pairing

1. Upload the code to your ESP32
2. Put your gamepad in pairing mode:
   - **PS4/PS5**: Hold PS + Share for 3 seconds
   - **Xbox**: Hold Xbox + Pair button for 3 seconds
   - **Switch Pro**: Hold Pairing button for 3 seconds
3. The gamepad should connect automatically

## Button Mapping

| Gamepad Input | RC Channel | Function |
|---------------|------------|----------|
| Left Stick X | CH1 | Steering |
| Left Stick Y | CH3 | Throttle/Brake |
| Right Stick Y | CH5 | Function R |
| Right Stick X | CH6 | Function L |
| D-Pad Up/Down | CH2 | Gearbox (3-position) |
| X (□) Button | CH4 | Horn |
| A (✕) Button | CH10 | Momentary 1 |
| B (○) Button | CH11 | Hazards |
| Y (△) Button | CH8 | Mode 1 |
| L1 Button | CH12 | Indicator Left |
| R1 Button | CH13 | Indicator Right |
| L2 Trigger | CH7 | Pot 2 |
| R2 Trigger | CH9 | Mode 2 |

## Files Modified

- `platformio.ini` - Added Bluepad32 library dependency
- `src/2_Remote.h` - Added BLUEPAD32_GAMEPAD configuration profile (needs to be added)
- `src/src/bluepad32_gamepad.h` - **NEW** Bluepad32 integration

## Code Integration

The following code needs to be added to `src/src.ino`:

### 1. Include (after other includes, ~line 92)

```cpp
#ifdef BLUEPAD32_COMMUNICATION
#include "src/bluepad32_gamepad.h"
#endif
```

### 2. Forward Declaration (~line 112)

```cpp
void readGamepadCommands();
```

### 3. Global Variable (~line 200)

```cpp
#ifdef BLUEPAD32_COMMUNICATION
boolean bluepad32Init = false;
#endif
```

### 4. Setup Initialization (~line 2100, after PPM_COMMUNICATION block)

```cpp
#elif defined BLUEPAD32_COMMUNICATION
  bluepad32Init = false;
  Serial.printf("Initializing Bluepad32 Bluetooth Gamepad ...\\n");
  Serial.printf("(Put your gamepad in pairing mode: PS+Share, Xbox+Pair, or Switch Pro pairing button)\\n");
  initBluepad32();
  while (!bluepad32Init) {
    BP32.update();
    readGamepadCommands();
    indicatorL.flash(70, 75, 500, 3);
    indicatorR.flash(70, 75, 500, 3);
    serialInterface();
    webInterface();
    rtc_wdt_feed();
  }
  Serial.printf("... Bluepad32 initialization successful!\\n");
```

### 5. Loop (~line 5920, after PPM_COMMUNICATION block)

```cpp
#elif defined BLUEPAD32_COMMUNICATION
  BP32.update();
  readGamepadCommands();
  mcpwmOutput();
```

### 6. New Function (~line 2400, after readIbusCommands())

```cpp
//
// =======================================================================================================
// READ BLUEPAD32 GAMEPAD SIGNALS
// =======================================================================================================
//

void readGamepadCommands() {
  updateGamepadChannels();

  if (!isGamepadReady()) {
    failSafe = true;
    failsafeRcSignals();
    return;
  } else {
    bluepad32Init = true;
    failSafe = false;
  }

  pulseWidthRaw[1] = getGamepadChannel(STEERING);
  pulseWidthRaw[2] = getGamepadChannel(GEARBOX);
  pulseWidthRaw[3] = getGamepadChannel(THROTTLE);
  pulseWidthRaw[4] = getGamepadChannel(HORN);
  pulseWidthRaw[5] = getGamepadChannel(FUNCTION_R);
  pulseWidthRaw[6] = getGamepadChannel(FUNCTION_L);
  pulseWidthRaw[7] = getGamepadChannel(POT2);
  pulseWidthRaw[8] = getGamepadChannel(MODE1);
  pulseWidthRaw[9] = getGamepadChannel(MODE2);
  pulseWidthRaw[10] = getGamepadChannel(MOMENTARY1);
  pulseWidthRaw[11] = getGamepadChannel(HAZARDS);
  pulseWidthRaw[12] = getGamepadChannel(INDICATOR_LEFT);
  pulseWidthRaw[13] = getGamepadChannel(INDICATOR_RIGHT);

  processRawChannels();
  failsafeRcSignals();
}
```

## Features

- ✅ Full 13-channel RC control
- ✅ Analog sticks for steering and throttle
- ✅ Button mapping for all functions
- ✅ 3-position gearbox control via D-pad
- ✅ Automatic failsafe on disconnect (1s timeout)
- ✅ Standard RC pulse-width output (1000-2000μs)

## Credits

- **Original Project**: TheDIYGuy999 - RC_Engine_Sound_ESP32
- **Bluepad32**: Ricardo Quesada
- **Integration**: Created with Claude Code (Anthropic)

## License

Same license as the original RC_Engine_Sound_ESP32 project.
Bluepad32 is licensed under Apache License 2.0.
