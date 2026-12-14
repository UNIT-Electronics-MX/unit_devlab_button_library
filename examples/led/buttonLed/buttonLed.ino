/**
 * @file buttonLed.ino
 * @brief Lights the user LED of the I2C button module while the button is held.
 *
 * Compatible with ESP32, RP2040/RP2350, STM32 and AVR.
 *
 * Works with the default address and also if the module address was changed.
 *
 * @author Jonathan Mejorado
 * @organization UNIT Electronics MX
 */

#include <Arduino.h>
#include <Wire.h>
#include <DevLab_Button.h>

#if defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350)
  #define I2C_BUS Wire
  #if defined(PIN_WIRE1_SDA) && defined(PIN_WIRE1_SCL) && \
      PIN_WIRE1_SDA == 24U && PIN_WIRE1_SCL == 25U
    // Pulsar connector pins.
    constexpr int SDA_PIN = 24;
    constexpr int SCL_PIN = 25;
    constexpr int RST_PIN = 16;  // D3 on the Pulsar
  #else
    // Generic RP2040/RP2350 wiring.
    constexpr int SDA_PIN = 12;
    constexpr int SCL_PIN = 13;
    constexpr int RST_PIN = 16;
  #endif
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_ESP32)
  #define I2C_BUS Wire
  constexpr int SDA_PIN = 6;
  constexpr int SCL_PIN = 7;
  constexpr int RST_PIN = 4;
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_STM32)
  // STM32duino: default I2C pins of the selected board.
  #define I2C_BUS Wire
  constexpr int SDA_PIN = SDA;
  constexpr int SCL_PIN = SCL;
  constexpr int RST_PIN = PB0;
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_AVR)
  // AVR has fixed I2C pins (Uno/Nano: A4/A5, Mega: 20/21, Leonardo: 2/3);
  // SDA/SCL come from the board variant and begin() ignores the pin numbers.
  #define I2C_BUS Wire
  constexpr int SDA_PIN = SDA;
  constexpr int SCL_PIN = SCL;
  constexpr int RST_PIN = 3;
  constexpr uint32_t I2C_FREQ = 100000UL;  // 400 kHz fails through the level shifter on the UNO
#else
#error "Use an ESP32, RP2040, RP2350, STM32, or AVR master"
#endif

DevLab_Button button(I2C_BUS, DevLab_Button::DEFAULT_ADDRESS, I2C_FREQ);
bool connected = false;

// The module is expected at the default address (0x30). If it was moved to
// another one, locate() searches the bus for it. Returns false while there is
// no module.
bool findButton() {
  if (connected) return true;
  if (!button.locate()) {
    Serial.println("Searching for the button module...");
    delay(1000U);
    return false;
  }
  connected = true;
  Serial.print("Button module at 0x");
  Serial.println(button.address(), HEX);
  return true;
}

bool ledLit = false;

void setup() {
  // RST wire to the module (optional). Release it: an unconfigured pin can hold the module in reset.
  pinMode(RST_PIN, INPUT);
  Serial.begin(115200);
  delay(500);
  button.beginRecovered(SDA_PIN, SCL_PIN);
}

void loop() {
  const bool wasConnected = connected;
  if (!findButton()) return;
  if (!wasConnected) {
    button.ledOff();  // The module may still have the LED on from a previous run.
    ledLit = false;
  }

  if (!button.update()) {
    Serial.println("Module lost");
    connected = false;
    return;
  }

  const bool pressed = button.isPressed();
  // Send a command only when needed; a failed one is retried on the next loop.
  if (pressed != ledLit) {
    if (pressed ? button.ledOn() : button.ledOff()) {
      ledLit = pressed;
      Serial.println(pressed ? "Pressed: LED on" : "Released: LED off");
    } else {
      Serial.println("ERROR: LED command failed");
      delay(500U);
    }
  }
  delay(10U);
}
