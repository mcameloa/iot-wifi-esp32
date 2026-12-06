# IoT – Wi-Fi data link (Arduino Uno + ESP8266)

Final deliverable for the Internet of Things course at Politécnico Grancolombiano.

An Arduino Uno drives an ESP-01 (ESP8266, AT firmware) with AT commands over SoftwareSerial, joins a Wi-Fi network and sends a reading to an HTTP server over TCP port 80. The server (`httpbin.org`) echoes the query string, which shows that the data crossed the network.

## Commands

Typed in the Serial Monitor, one character, case-insensitive. Line endings and spaces are ignored.

| Command | Action |
|---|---|
| `C` | Join the Wi-Fi network and show the IP |
| `I` | Show the IP address (`AT+CIFSR`) |
| `S` | Send one reading (HTTP GET) |
| `D` | Leave the Wi-Fi network |
| anything else | Reports `Comando invalido`; the link state does not change |

The link state is printed after every command. The sketch also joins the network once at startup.

## Wiring

| ESP-01 | Arduino Uno |
|---|---|
| TX | D2 (SoftwareSerial RX) |
| RX | D3 (SoftwareSerial TX) |
| VCC, CH_PD (EN) | 3.3 V |
| GND | GND |

Serial speeds: monitor 9600 baud, ESP-01 115200 baud (8N1).

On real hardware the D3 → ESP-01 RX line needs a 1 kΩ / 2 kΩ divider (5 V to 3.3 V), and the ESP-01 needs its own 3.3 V supply of at least 500 mA with a common ground: the Uno 3.3 V pin supplies about 50 mA. SoftwareSerial is unreliable at 115200 on a real board: set the module to 9600 with `AT+UART_DEF=9600,8,1,0,0` and change `ESP_BAUD`.

## Simulation (Wokwi)

Wokwi models the ESP-01 with AT firmware and a virtual open network, `Wokwi-GUEST`, with Internet access.

1. Create a new Arduino Uno project at <https://wokwi.com>.
2. Replace `sketch.ino` with `wifi_esp8266/wifi_esp8266.ino` and `diagram.json` with `wifi_esp8266/diagram.json`.
3. Start the simulation and type `C`, `I`, `S`, `D` or any other character in the Serial Monitor.

If garbage appears in the monitor, set `ESP_BAUD` to 9600.

## Evidence

See `evidencias/`. Simulation link: _to be added_.

## Limits

The simulation supports the AT command sequence, the association with the virtual network, the IP assignment and the HTTP exchange. It does not support the real radio, the current draw of a physical build, or a connection to devices outside the simulator. HTTP is unencrypted and the server is a third-party public service.

## Hardware

Open `wifi_esp8266/wifi_esp8266.ino` in the Arduino IDE, select **Arduino Uno** and upload.
