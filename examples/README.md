# DevLab_Button examples

| Example | Purpose |
|---|---|
| `button/basic` | Print the button state every 200 ms. |
| `button/readButton` | Print "Pressed" / "Released" whenever the button state changes. |
| `button/buttonEvents` | Print each press (with a counter) and release edge once, using `update()`. |
| `led/buttonLed` | Light the user LED while the button is held. |
| `led/userLed` | Turn the user LED on and off, fire a timed pulse and set the pulse time from Serial. |
| `advanced/multiButton` | Several button modules at once, each with its own LED. Gives every new module the next free address. |
| `digital/rawSignal` | Read the SIGNAL pin of header J2 with a digital input, without I2C (LOW = pressed). |
| `digital/resetPin` | Reset the module from a digital pin wired to test point TP1 (RST). Type `r` in Serial. |
| `i2c/findModule` | Find every button module on the bus, blink each LED, and reconnect by itself if the address changes. |
| `i2c/changeAddress` | Change, restore and search the module address from Serial. |

You do not need to know the module address: the examples use the default one
(`0x30`) and, if it was changed, search the bus for the module. They also
reconnect if it is unplugged. With several button modules and none at `0x30`,
pick one in the code: `DevLab_Button button(Wire, 0x35);`.

All examples verify Device ID `0x0110` before sending any command. The button
state is read with command `0x80`, which returns one byte: bit 0 is S2 (PA2),
1 = pressed; bits 7..1 are always 0 (a frame with those bits set is rejected).
The firmware samples the pin every 5 ms and debounces it over 4 samples.

Wiring (`Wire`):

| Master | SDA | SCL |
|---|---|---|
| ESP32 | GPIO6 | GPIO7 |
| Pulsar RP2350A | GPIO24 | GPIO25 |
| Other RP2040 / RP2350 | GPIO12 | GPIO13 |

Connect the master's GND to the module's GND and use Serial at 115200 baud.
To change the address, open Serial and use `scan`, `use <hex>`, `change <hex>`,
`reset`, `read` or `info`; for example `change 31`.

## Standard examples

Every DevLab library has these five (see `ARDUINO_LIBRARY_STANDARD.md`):

| Example | Purpose |
|---|---|
| `button/basic` | The shortest useful read or action, with a connection check. |
| `i2c/findModule` | Find the module at any address and reconnect if it is unplugged. |
| `i2c/changeAddress` | Serial commands `scan`, `use <hex>`, `change <hex>`, `reset`, `read`, `info`. |
| `digital/resetPin` | Reset the module from a board pin wired to its RST pin (active LOW). Type `r` in Serial. |
| `advanced/multiButton` | Several modules at once; every new module gets the next free address from `0x40`. |

Every example sets `RST_PIN` as `INPUT` in `setup()`, so the RST wire can stay
connected: Pulsar RP2350A D3 (GPIO16), other RP2040/RP2350 GPIO16, ESP32 GPIO4,
STM32 PB0, AVR D3.
