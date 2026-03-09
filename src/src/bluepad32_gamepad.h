/*
 * Bluepad32 Gamepad Integration for RC Engine Sound ESP32
 * Supports: PS4, PS5, Xbox One, Xbox Series X|S, Nintendo Switch Pro, and other Bluetooth gamepads
 *
 * Based on Bluepad32 library: https://github.com/ricardoquesada/bluepad32
 */

#ifndef BLUEPAD32_GAMEPAD_H
#define BLUEPAD32_GAMEPAD_H

#ifdef BLUEPAD32_COMMUNICATION

#include <Arduino.h>
#include <Bluepad32.h>

// Gamepad instance pointer
ControllerPtr myController = nullptr;

// Gamepad state variables
int16_t gamepadChannels[14] = {0}; // 0-13, index 0 unused (channels start at 1)
bool gamepadConnected = false;
unsigned long lastGamepadUpdate = 0;
const unsigned long GAMEPAD_TIMEOUT = 1000; // 1 second timeout

// This callback gets called any time a new gamepad is connected
void onConnectedController(ControllerPtr ctl) {
    if (myController == nullptr) {
        Serial.println("CALLBACK: Gamepad connected!");
        // It's the same as using ctl->index() == 0
        myController = ctl;
        gamepadConnected = true;

        // Print controller info
        ControllerProperties properties = ctl->getProperties();
        Serial.print("Controller model: ");
        switch (properties.type) {
            case CONTROLLER_TYPE_PS4:
                Serial.println("PS4");
                break;
            case CONTROLLER_TYPE_PS5:
                Serial.println("PS5");
                break;
            case CONTROLLER_TYPE_XBOX_ONE_S:
                Serial.println("Xbox One S");
                break;
            case CONTROLLER_TYPE_SWITCH_PRO:
                Serial.println("Nintendo Switch Pro");
                break;
            default:
                Serial.println("Generic");
                break;
        }
    }
}

void onDisconnectedController(ControllerPtr ctl) {
    if (myController == ctl) {
        Serial.println("CALLBACK: Gamepad disconnected!");
        myController = nullptr;
        gamepadConnected = false;

        // Reset all channels to neutral on disconnect
        for (int i = 0; i < 14; i++) {
            gamepadChannels[i] = 1500;
        }
    }
}

// Initialize Bluepad32
void initBluepad32() {
    Serial.println("Initializing Bluepad32...");

    // Set Bluepad32 firmware version
    BP32.setup(&onConnectedController, &onDisconnectedController);

    // Forget stored Bluetooth devices (optional - comment out if you want pairing to persist)
    // BP32.forgetBluetoothKeys();

    Serial.println("Bluepad32 initialized. Waiting for gamepad connection...");
    Serial.println("Put your gamepad in pairing mode (e.g., hold PS+Share or Xbox+Pair button)");
}

// Map analog stick value (-511 to 512) to RC pulse width (1000 to 2000)
int16_t mapAnalogToRC(int32_t value, bool invert = false) {
    if (invert) {
        value = -value;
    }
    // Map from -512...512 to 1000...2000
    return map(value, -512, 512, 1000, 2000);
}

// Map trigger value (0 to 1023) to RC pulse width (1000 to 2000)
int16_t mapTriggerToRC(int32_t value) {
    return map(value, 0, 1023, 1000, 2000);
}

// Map button to 3-position switch (1000, 1500, 2000)
int16_t mapDPadToGearbox(int8_t dpadUp, int8_t dpadDown) {
    if (dpadUp) {
        return 2000; // Gear up
    } else if (dpadDown) {
        return 1000; // Gear down
    } else {
        return 1500; // Neutral
    }
}

// Map button state to RC pulse (1000 = off, 2000 = on)
int16_t mapButtonToRC(bool pressed) {
    return pressed ? 2000 : 1000;
}

// Update gamepad channels from controller input
void updateGamepadChannels() {
    if (myController && myController->isConnected()) {
        gamepadConnected = true;
        lastGamepadUpdate = millis();

        // Read analog sticks
        // Left Stick X -> Steering (CH1)
        gamepadChannels[1] = mapAnalogToRC(myController->axisX());

        // Left Stick Y -> Throttle (CH3) - inverted because stick up = forward
        gamepadChannels[3] = mapAnalogToRC(myController->axisY(), true);

        // Right Stick Y -> Function R (CH5)
        gamepadChannels[5] = mapAnalogToRC(myController->axisRY(), true);

        // Right Stick X -> Function L (CH6)
        gamepadChannels[6] = mapAnalogToRC(myController->axisRX());

        // D-Pad Up/Down -> Gearbox (CH2)
        gamepadChannels[2] = mapDPadToGearbox(myController->dpad() & 0x01, myController->dpad() & 0x02);

        // Buttons
        gamepadChannels[4] = mapButtonToRC(myController->x());      // X/Square -> Horn (CH4)
        gamepadChannels[10] = mapButtonToRC(myController->a());     // A/Cross -> Momentary1 (CH10)
        gamepadChannels[11] = mapButtonToRC(myController->b());     // B/Circle -> Hazards (CH11)
        gamepadChannels[8] = mapButtonToRC(myController->y());      // Y/Triangle -> Mode1 (CH8)
        gamepadChannels[12] = mapButtonToRC(myController->l1());    // L1 -> Indicator Left (CH12)
        gamepadChannels[13] = mapButtonToRC(myController->r1());    // R1 -> Indicator Right (CH13)

        // Triggers
        gamepadChannels[7] = mapTriggerToRC(myController->brake()); // L2 -> Pot2 (CH7)
        gamepadChannels[9] = mapTriggerToRC(myController->throttle()); // R2 -> Mode2 (CH9)

    } else {
        // Check for timeout
        if (millis() - lastGamepadUpdate > GAMEPAD_TIMEOUT) {
            gamepadConnected = false;
        }
    }
}

// Check if gamepad initialization is complete
bool isGamepadReady() {
    return gamepadConnected;
}

// Get channel value in microseconds (1000-2000)
int16_t getGamepadChannel(uint8_t channel) {
    if (channel >= 1 && channel <= 13) {
        return gamepadChannels[channel];
    }
    return 1500; // Return neutral if invalid channel
}

#endif // BLUEPAD32_COMMUNICATION

#endif // BLUEPAD32_GAMEPAD_H
