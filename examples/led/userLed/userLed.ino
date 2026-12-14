/**
 * @file userLed.ino
 * @brief Controls the user LED of the I2C button module and reports the button.
 *
 * ledOn() and ledOff() switch the LED, and ledPulse() lights it for the
 * stored pulse time (setPulseTime / readPulseTime) and turns it off by
 * itself. The module cannot report whether the LED is lit, so the sketch only
 * reports whether each command was acknowledged.
 *
 * Serial commands (115200 baud):
 *   on            turn the LED on
 *   off           turn the LED off
 *   pulse         one timed pulse (duration set with "time")
 *   time <ms>     pulse duration, 25..1000 in steps of 25 (stored in module)
 *   read          print the pulse time and the button state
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

static void printHelp() {
  Serial.println("Commands: on | off | pulse | time <ms> | read");
}

static void printReading() {
  uint16_t ms = 0U;
  if (button.readPulseTime(ms)) {
    Serial.print("pulse time = ");
    Serial.print(ms);
    Serial.println(" ms");
  } else {
    Serial.println("ERROR: pulse time read failed");
  }

  bool pressed = false;
  if (button.readPressed(pressed)) {
    Serial.println(pressed ? "button: pressed" : "button: released");
  } else {
    Serial.println("ERROR: button read failed");
  }
}

static void handleCommand(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) return;

  if (line == "on") {
    Serial.println(button.ledOn() ? "LED on" : "ERROR: on failed");
  } else if (line == "off") {
    Serial.println(button.ledOff() ? "LED off" : "ERROR: off failed");
  } else if (line == "pulse") {
    Serial.println(button.ledPulse() ? "pulse started" : "ERROR: pulse failed or one is still running");
  } else if (line.startsWith("time ")) {
    const long ms = line.substring(5).toInt();
    if (ms < 25L || ms > 1000L || ms % 25L != 0L) {
      Serial.println("ERROR: time must be 25..1000 in steps of 25");
    } else {
      Serial.println(button.setPulseTime((uint16_t)ms) ? "pulse time stored" : "ERROR: time failed");
    }
  } else if (line == "read") {
    printReading();
  } else {
    printHelp();
  }
}

void setup() {
  // RST wire to the module (optional). Release it: an unconfigured pin can hold the module in reset.
  pinMode(RST_PIN, INPUT);
  Serial.begin(115200);
  // Wait 3 s so the Serial monitor can attach before the module status is printed.
  delay(3000U);

  button.beginRecovered(SDA_PIN, SCL_PIN);
  printHelp();
}

void loop() {
  static String line;
  if (!findButton()) return;

  while (Serial.available() > 0) {
    const char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (line.length() > 0) {
        // Check that the module is still there; if not, search for it again.
        connected = button.connect(button.address());
        if (!connected) {
          Serial.println("Module lost");
          return;  // keeps the command until the module is found
        }
        handleCommand(line);
      }
      line = "";
    } else {
      line += c;
    }
  }
}
