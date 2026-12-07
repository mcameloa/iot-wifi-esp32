# IoT – Wi-Fi data link (ESP32 + HTTP server)

Final deliverable for the Internet of Things course at Politécnico Grancolombiano.

An ESP32 (simulated in Wokwi) joins the open virtual network `Wokwi-GUEST`, gets an IP address and sends a reading to a public HTTP server (`httpbin.org`, TCP port 80). The server answers with `HTTP/1.1 200 OK`, which shows that the data crossed the network.

## Why an ESP32 and not an Arduino Uno + ESP-01

The assignment asked for an Arduino Uno driving an ESP8266 (ESP-01) with AT commands. In the group's Wokwi sessions the simulated ESP-01 never answered the AT commands (several wirings, both pin orders, 9600 and 115200 baud, retries for a minute; the unmodified Wokwi example only printed garbage). The cause was not determined. The instructor allowed another Wi-Fi board, so the link was built with an ESP32. The AT-command practice over UART is therefore not demonstrated.

## Commands

Typed in the Serial Monitor (115200 baud), one character, case-insensitive. Line endings are ignored.

| Command | Action |
|---|---|
| `C` | Join the Wi-Fi network and show the IP |
| `I` | Show the link state |
| `S` | Send one reading (`GET /get?lectura=n`) |
| `D` | Leave the Wi-Fi network |
| anything else | Reports an invalid command; the link does not change |

The sketch does not join the network at startup: press `C`. Messages printed by the sketch are in Spanish because they are the evidence quoted in the paper.

## Circuit

A single ESP32 DevKit, no external parts. The Serial Monitor goes over USB (UART0) and the network over the built-in Wi-Fi. Wokwi network notes: `Wokwi-GUEST` is open, the channel is passed as the third argument of `WiFi.begin()` to skip the scan, and ping does not work (the gateway has no ICMP).

## Simulation (Wokwi)

1. Create a new ESP32 project at <https://wokwi.com>.
2. Replace `sketch.ino` with `wifi_esp32/wifi_esp32.ino` and `diagram.json` with `wifi_esp32/diagram.json`.
3. Start the simulation and type `C`, `I`, `S`, `D` or any other character in the Serial Monitor.

## Evidence

- `evidencias/serial_log.txt`: raw Serial Monitor output of the ten-command run (S, C, S, X, C, I, S, X, D, I). Both sends got `HTTP/1.1 200 OK`; the board received IP `10.10.0.2`.
- `evidencias/fig2_wokwi_circuit.png` and `evidencias/fig3_serial_monitor.png`: screenshots of the circuit and the Serial Monitor.
- Live simulation: <https://wokwi.com/projects/482702651805329409>

## Limits

Tests were run from the Wokwi Serial Monitor with a simulated board. They support the program logic and the HTTP exchange inside the simulator. They do not support the real radio, power consumption, reconnecting after `D`, or the content of the server response (the sketch prints only the status line). HTTP is unencrypted and the server is a third-party public service.

## Hardware

Open `wifi_esp32/wifi_esp32.ino` in the Arduino IDE with the ESP32 board package, select an ESP32 Dev Module and upload. Set `WIFI_SSID`, `WIFI_PASS` and remove the channel argument (or set your own).
