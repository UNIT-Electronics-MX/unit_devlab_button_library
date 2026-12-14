/**
 * @file resetPin.ino
 * @brief Resets the button module from a digital pin of your board.
 *
 * Wiring, besides SDA, SCL, VCC and GND:
 *
 *   RST_PIN  ->  test point TP1 (RST) of the module
 *
 *   Pulsar RP2350A: D3 (GPIO16)   Other RP2040/RP2350: GPIO16
 *   ESP32: GPIO4                  STM32: PB0              AVR: D3
 *
 * Type "r" in Serial (115200 baud). The sketch turns the module LED on, holds
 * RST low, checks that the module stops answering, releases it and waits for
 * it to come back. The LED turns off because the module restarted. The I2C
 * address is kept.
 *
 * The pin is only driven LOW or left floating, never HIGH: the module has its
 * own pull-up.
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
  Serial.println("Type r to reset it");
  return true;
}

void holdReset() {
  digitalWrite(RST_PIN, LOW);
  pinMode(RST_PIN, OUTPUT);
}

void releaseReset() {
  pinMode(RST_PIN, INPUT);
}

void resetModule() {
  button.ledOn();  // Visible mark: a reset turns the LED off.
  delay(1000U);

  Serial.println("RST low...");
  holdReset();
  delay(50U);
  bool pressed = false;
  const bool stillAnswers = button.readPressed(pressed);
  delay(500U);
  releaseReset();
  delay(300U);  // Boot time.

  if (stillAnswers) {
    Serial.println("FAIL: the module kept answering. Check the wire to TP1.");
    button.ledOff();
    return;
  }
  Serial.println("OK: the module stopped answering while RST was low");

  connected = false;
  if (findButton()) Serial.println("OK: the module is back");
}

void setup() {
  releaseReset();
  Serial.begin(115200);
  delay(500);
  button.beginRecovered(SDA_PIN, SCL_PIN);
}

void loop() {
  if (!findButton()) return;

  if (Serial.available() > 0 && Serial.read() == 'r') resetModule();
}
