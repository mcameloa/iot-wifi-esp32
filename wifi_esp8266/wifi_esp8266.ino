/*
 * Wi-Fi data link: Arduino Uno + ESP8266 (ESP-01, AT firmware)
 * IoT course, Final deliverable - Politecnico Grancolombiano
 *
 * The Arduino drives the ESP-01 with AT commands over SoftwareSerial,
 * joins a Wi-Fi network and sends a reading to an HTTP server over IP
 * (TCP port 80). The server echoes the query string, which proves that
 * the data crossed the network.
 *
 * Wiring (same as the reference circuit of the assignment):
 *   ESP-01 TX  -> Arduino D2 (SoftwareSerial RX)
 *   ESP-01 RX  <- Arduino D3 (SoftwareSerial TX; 5 V -> 3.3 V divider on real hardware)
 *   ESP-01 VCC and CH_PD/EN -> 3.3 V, ESP-01 GND -> GND
 *
 * Commands typed in the Serial Monitor (case-insensitive, one character):
 *   'C'  join the Wi-Fi network
 *   'I'  show the IP address assigned to the module
 *   'S'  send one reading to the server (HTTP GET)
 *   'D'  leave the Wi-Fi network
 *   any other character is reported as invalid; the link state is NOT changed
 *
 * The link state is kept in 'linkUp' and printed after every command, so
 * it is visible that an invalid command does not alter an active link.
 */

#include <SoftwareSerial.h>

// ---- Pin assignment ----
const byte ESP_RX_PIN = 2;  // Arduino RX <- ESP-01 TX
const byte ESP_TX_PIN = 3;  // Arduino TX -> ESP-01 RX

// ---- Serial speeds ----
// Monitor speed. ESP_BAUD must match the module firmware (Ai-Thinker default
// is 115200). If garbage appears in the monitor, change ESP_BAUD to 9600.
// On a real board SoftwareSerial is unreliable at 115200: set the module to
// 9600 with AT+UART_DEF=9600,8,1,0,0 and use 9600 here.
const long MONITOR_BAUD = 9600;
const long ESP_BAUD = 115200;

// ---- Network settings ----
const char WIFI_SSID[] = "Wokwi-GUEST";  // open network provided by Wokwi
const char WIFI_PASS[] = "";
const char SERVER_HOST[] = "httpbin.org";  // echoes the query string as JSON
const int SERVER_PORT = 80;

// ---- Timeouts (ms) ----
const unsigned long T_SHORT = 2000;
const unsigned long T_JOIN = 20000;
const unsigned long T_CONNECT = 10000;
const unsigned long T_RESPONSE = 15000;

SoftwareSerial esp(ESP_RX_PIN, ESP_TX_PIN);

bool linkUp = false;       // true after a successful AT+CWJAP
unsigned int sequence = 0; // reading counter sent to the server

// Result of waiting for a module reply.
enum WaitResult { WAIT_OK, WAIT_FAIL, WAIT_TIMEOUT };

// Reads the module output, echoing it to the Serial Monitor, until 'okText'
// or 'failText' is seen or the timeout expires. A sliding window of the last
// characters is used so the reply can be arbitrarily long without buffering it.
WaitResult waitFor(const char *okText, const char *failText, unsigned long timeoutMs) {
  char window[24] = {0};
  const byte windowSize = sizeof(window) - 1;
  const byte okLen = strlen(okText);
  const byte failLen = failText ? strlen(failText) : 0;
  unsigned long start = millis();

  while (millis() - start < timeoutMs) {
    if (!esp.available()) {
      continue;
    }
    char c = esp.read();
    Serial.write(c);

    // Slide the window one character to the left and append the new one.
    memmove(window, window + 1, windowSize - 1);
    window[windowSize - 1] = c;
    window[windowSize] = '\0';

    if (okLen && memcmp(window + windowSize - okLen, okText, okLen) == 0) {
      return WAIT_OK;
    }
    if (failLen && memcmp(window + windowSize - failLen, failText, failLen) == 0) {
      return WAIT_FAIL;
    }
  }
  return WAIT_TIMEOUT;
}

// Sends one AT command and waits for its reply. Returns true on success.
bool sendAt(const char *command, const char *okText, const char *failText, unsigned long timeoutMs) {
  Serial.print(F("\n>> "));
  Serial.println(command);
  esp.println(command);
  WaitResult result = waitFor(okText, failText, timeoutMs);
  if (result == WAIT_TIMEOUT) {
    Serial.println(F("\n[AT] Tiempo de espera agotado"));
  }
  return result == WAIT_OK;
}

void printLinkState() {
  Serial.print(F("\nEstado del enlace Wi-Fi: "));
  Serial.println(linkUp ? F("CONECTADO") : F("DESCONECTADO"));
}

// Checks that the module answers and puts it in station mode.
bool initModule() {
  for (byte attempt = 0; attempt < 3; attempt++) {
    if (sendAt("AT", "OK", "ERROR", T_SHORT)) {
      return sendAt("AT+CWMODE=1", "OK", "ERROR", T_SHORT);
    }
  }
  Serial.println(F("\n[ESP] El modulo no responde. Revise conexiones y velocidad."));
  return false;
}

// Joins the access point and prints the assigned IP address.
void joinWifi() {
  char command[64];
  snprintf(command, sizeof(command), "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
  linkUp = sendAt(command, "OK", "FAIL", T_JOIN);
  if (linkUp) {
    sendAt("AT+CIFSR", "OK", "ERROR", T_SHORT);
  }
}

void leaveWifi() {
  if (sendAt("AT+CWQAP", "OK", "ERROR", T_SHORT)) {
    linkUp = false;
  }
}

// Sends one reading as an HTTP GET over a TCP connection and prints the reply.
bool sendReading() {
  if (!linkUp) {
    Serial.println(F("[ENVIO] No hay enlace Wi-Fi. Use C para conectar."));
    return false;
  }

  char path[48];
  char request[128];
  char command[48];

  sequence++;
  snprintf(path, sizeof(path), "/get?node=uno&n=%u&ms=%lu", sequence, millis());
  snprintf(request, sizeof(request),
           "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n",
           path, SERVER_HOST);

  // 1) Open the TCP connection to the server.
  snprintf(command, sizeof(command), "AT+CIPSTART=\"TCP\",\"%s\",%d", SERVER_HOST, SERVER_PORT);
  if (!sendAt(command, "OK", "ERROR", T_CONNECT)) {
    Serial.println(F("[ENVIO] No se pudo abrir la conexion TCP."));
    return false;
  }

  // 2) Announce the request length and wait for the '>' prompt.
  snprintf(command, sizeof(command), "AT+CIPSEND=%u", (unsigned int)strlen(request));
  if (!sendAt(command, ">", "ERROR", T_SHORT)) {
    Serial.println(F("[ENVIO] El modulo no acepto el envio."));
    sendAt("AT+CIPCLOSE", "OK", "ERROR", T_SHORT);
    return false;
  }

  // 3) Send the request body and wait for the module to confirm it.
  Serial.print(F("\n>> "));
  Serial.print(request);
  esp.print(request);
  if (waitFor("SEND OK", "ERROR", T_SHORT * 2) != WAIT_OK) {
    Serial.println(F("\n[ENVIO] El modulo no confirmo el envio."));
    sendAt("AT+CIPCLOSE", "OK", "ERROR", T_SHORT);
    return false;
  }

  // 4) Read the HTTP status line and the echoed data.
  bool ok = (waitFor("200 OK", "CLOSED", T_RESPONSE) == WAIT_OK);
  waitFor("CLOSED", NULL, T_SHORT);  // server closes the connection
  Serial.println();
  Serial.println(ok ? F("[ENVIO] Respuesta HTTP 200: dato entregado por IP.")
                    : F("[ENVIO] No se recibio HTTP 200."));
  return ok;
}

// Interprets one character typed in the Serial Monitor.
void processCommand(char command) {
  // Terminals append line endings; they are not commands.
  if (command == '\r' || command == '\n' || command == ' ') {
    return;
  }

  Serial.print(F("\n[SERIAL] Comando recibido: "));
  Serial.println(command);

  switch (toupper(command)) {
    case 'C':
      joinWifi();
      break;
    case 'I':
      sendAt("AT+CIFSR", "OK", "ERROR", T_SHORT);
      break;
    case 'S':
      sendReading();
      break;
    case 'D':
      leaveWifi();
      break;
    default:
      Serial.print(F("Comando invalido: '"));
      Serial.print(command);
      Serial.println(F("'. Use C, I, S o D. El estado del enlace no cambia."));
      break;
  }
  printLinkState();
}

void setup() {
  Serial.begin(MONITOR_BAUD);
  esp.begin(ESP_BAUD);
  delay(1000);  // give the module time to boot

  Serial.println(F("Sistema listo. Comandos: C (conectar), I (IP), S (enviar), D (desconectar)"));
  if (initModule()) {
    joinWifi();
  }
  printLinkState();
}

void loop() {
  if (Serial.available()) {
    processCommand(Serial.read());
  }
}
