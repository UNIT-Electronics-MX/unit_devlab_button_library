/**
 * @file multiButton.ino
 * @brief Uses several button modules at different I2C addresses at once.
 *
 * It finds every button module on the bus, whatever its address, and handles
 * each one separately: the LED of a module lights while its button is held.
 * It also works with a single module.
 *
 * Addresses are assigned automatically. Every new module comes at 0x30, so the
 * sketch moves it to the next free address (0x40, 0x41, ...) and leaves 0x30
 * free for the following one. Connect new modules ONE AT A TIME and wait for
 * the "New module" message: two modules at 0x30 cannot be told apart.
 *
 * The address is stored in the module and kept after power loss.
 *
 * Serial commands (115200 baud):
 *   scan           search the bus again
 *   change 40 45   move the module at 0x40 to 0x45
 *   auto off       stop assigning addresses ("auto on" resumes)
 *
 * To put a module back at 0x30: "auto off", then "change 40 30".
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

constexpr uint8_t MAX_BUTTONS = 8U;
constexpr uint8_t FIRST_ASSIGNED_ADDRESS = 0x40U;
constexpr uint32_t NEW_MODULE_CHECK_MS = 1000U;

// One object per module, all on the same bus.
DevLab_Button buttons[MAX_BUTTONS];
uint8_t buttonCount = 0U;
bool autoAssign = true;
uint32_t lastCheckMs = 0U;
String inputLine;

void printAddress(uint8_t address) {
  Serial.print("0x");
  if (address < 0x10U) Serial.print('0');
  Serial.print(address, HEX);
}

// Finds the modules and gives each object one of the addresses.
void scanButtons() {
  uint8_t list[MAX_BUTTONS];
  const uint8_t found = buttons[0].findDevices(list, MAX_BUTTONS);

  buttonCount = 0U;
  for (uint8_t i = 0U; i < found; ++i) {
    if (!buttons[buttonCount].connect(list[i])) continue;
    buttons[buttonCount].ledOff();
    ++buttonCount;
  }

  Serial.print("Button modules: ");
  Serial.print(buttonCount);
  for (uint8_t i = 0U; i < buttonCount; ++i) {
    Serial.print("  ");
    printAddress(buttons[i].address());
  }
  Serial.println();
}

// First address, from 0x40 up, where no device answers. Returns 0 if none.
uint8_t nextFreeAddress() {
  for (uint8_t address = FIRST_ASSIGNED_ADDRESS; address <= 0x77U; ++address) {
    if (!buttons[0].bus().ping(address)) return address;
  }
  return 0U;
}

// If there is a button module at the factory address, moves it to the next free
// one. Returns true when it did.
bool assignNewModule() {
  const uint8_t factory = DevLab_Button::DEFAULT_ADDRESS;
  if (!buttons[0].protocol().matchesExpectedDevice(factory)) return false;

  const uint8_t address = nextFreeAddress();
  if (address == 0U || !buttons[0].protocol().setI2cAddress(factory, address)) {
    Serial.println("ERROR: could not assign an address to the new module");
    return false;
  }
  Serial.print("New module: 0x30 -> ");
  printAddress(address);
  Serial.println();
  return true;
}

void changeAddress(uint8_t from, uint8_t to) {
  for (uint8_t i = 0U; i < buttonCount; ++i) {
    if (buttons[i].address() != from) continue;
    // Fails if another device already uses the new address.
    Serial.println(buttons[i].changeAddress(to) ? "OK: address changed"
                                                : "ERROR: address not changed");
    scanButtons();
    return;
  }
  Serial.println("ERROR: no button module at that address");
}

void printHelp() {
  Serial.println("Commands: scan | change <old_hex> <new_hex> | auto on | auto off");
}

void processCommand(String line) {
  line.trim();
  line.toLowerCase();

  if (line == "scan") {
    scanButtons();
    return;
  }
  if (line == "auto on" || line == "auto off") {
    autoAssign = line == "auto on";
    Serial.println(autoAssign ? "Automatic addresses: on" : "Automatic addresses: off");
    return;
  }
  if (line.startsWith("change ")) {
    char *end = nullptr;
    const long from = strtol(line.c_str() + 7, &end, 16);
    const long to = strtol(end, nullptr, 16);
    if (from >= 0x08L && from <= 0x77L && to >= 0x08L && to <= 0x77L) {
      changeAddress((uint8_t)from, (uint8_t)to);
      return;
    }
  }
  printHelp();
}

void readCommands() {
  while (Serial.available() > 0) {
    const char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (inputLine.length() > 0U) processCommand(inputLine);
      inputLine = "";
    } else if (inputLine.length() < 32U) {
      inputLine += c;
    }
  }
}

void setup() {
  // RST wire to the module (optional). Release it: an unconfigured pin can hold the module in reset.
  pinMode(RST_PIN, INPUT);
  Serial.begin(115200);
  // Wait 3 s so the Serial monitor can attach.
  delay(3000U);

  for (uint8_t i = 0U; i < MAX_BUTTONS; ++i) {
    buttons[i].begin(SDA_PIN, SCL_PIN, I2C_FREQ);
  }
  assignNewModule();
  scanButtons();
  printHelp();
}

void loop() {
  readCommands();

  // Look for a newly connected module once per second.
  if (autoAssign && buttonCount < MAX_BUTTONS && millis() - lastCheckMs >= NEW_MODULE_CHECK_MS) {
    lastCheckMs = millis();
    if (assignNewModule()) scanButtons();
  }

  if (buttonCount == 0U) {
    delay(1000U);
    scanButtons();
    return;
  }

  for (uint8_t i = 0U; i < buttonCount; ++i) {
    DevLab_Button &button = buttons[i];
    if (!button.update()) {
      Serial.print("Lost the module at ");
      printAddress(button.address());
      Serial.println();
      scanButtons();
      return;
    }
    if (button.wasPressed()) {
      button.ledOn();
      printAddress(button.address());
      Serial.println(" pressed");
    }
    if (button.wasReleased()) {
      button.ledOff();
      printAddress(button.address());
      Serial.println(" released");
    }
  }
  delay(10U);
}
