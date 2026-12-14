/**
 * @file findModule.ino
 * @brief Finds button modules without knowing their address.
 *
 * findDevices()  lists every button module on the bus.
 * connect()      selects which one to talk to (it does not change the module).
 * locate()       reconnects: tries the current address, otherwise searches.
 *
 * None of them writes to the module; to store a new address see the
 * changeAddress example.
 *
 * At start each module found blinks its LED. After that the sketch prints the
 * button of one module and searches again if it stops answering.
 *
 * Open the Serial monitor at 115200 baud.
 * Compatible with ESP32, RP2040/RP2350, STM32 and AVR.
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

constexpr uint8_t MAX_MODULES = 8U;

DevLab_Button button(I2C_BUS, DevLab_Button::DEFAULT_ADDRESS, I2C_FREQ);
bool lastPressed = false;
bool connected = false;

void printAddress(uint8_t address) {
  Serial.print("0x");
  if (address < 0x10U) Serial.print('0');
  Serial.print(address, HEX);
}

void listModules() {
  uint8_t list[MAX_MODULES];
  const uint8_t count = button.findDevices(list, MAX_MODULES);
  Serial.print("Button modules found: ");
  Serial.println(count);

  for (uint8_t i = 0U; i < count; ++i) {
    if (!button.connect(list[i])) continue;
    Serial.print("  ");
    printAddress(list[i]);
    Serial.println(button.ledPulse() ? "  (LED blinked)" : "");
    delay(500U);
  }

  // Stay with the first one.
  if (count > 0U) button.connect(list[0]);
}

void showConnection() {
  Serial.print("Connected to ");
  printAddress(button.address());
  Serial.println(". Press the button.");
}

void setup() {
  // RST wire to the module (optional). Release it: an unconfigured pin can hold the module in reset.
  pinMode(RST_PIN, INPUT);
  Serial.begin(115200);
  // Wait 3 s so the Serial monitor can attach before the results are printed.
  delay(3000U);

  button.beginRecovered(SDA_PIN, SCL_PIN);
  if (!button.busReady()) {
    Serial.println("ERROR: I2C bus is blocked");
  }

  listModules();
  connected = button.isConnected();
  if (connected) showConnection();
}

void loop() {
  if (!connected) {
    connected = button.locate();
    if (connected) {
      lastPressed = false;
      showConnection();
    } else {
      Serial.println("Searching... (no module, or more than one)");
      delay(1000U);
    }
    return;
  }

  bool pressed = false;
  if (!button.readPressed(pressed)) {
    Serial.println("Module lost");
    connected = false;
    return;
  }
  if (pressed != lastPressed) {
    lastPressed = pressed;
    Serial.println(pressed ? "Pressed" : "Released");
  }
  delay(20U);
}
