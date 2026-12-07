/*
 * Wi-Fi data link: ESP32 (simulated in Wokwi) -> HTTP server
 * IoT course, Final deliverable - Politecnico Grancolombiano
 *
 * The board joins the open Wi-Fi network of the Wokwi simulator, gets an IP
 * address and sends a reading to a public HTTP server over TCP (port 80).
 * The server answers with a status line, which proves that the data crossed
 * the network.
 *
 * Commands typed in the Serial Monitor (one character per command):
 *   'C'  join the Wi-Fi network
 *   'I'  show the link state (CONECTADO / DESCONECTADO)
 *   'S'  send one reading (HTTP GET); fails cleanly when there is no link
 *   'D'  leave the Wi-Fi network
 *   any other character is reported as invalid and the link is NOT changed
 */

#include <WiFi.h>

// ---- Network settings ----
const char* WIFI_SSID = "Wokwi-GUEST";  // open network provided by Wokwi
const char* WIFI_PASS = "";
const int WIFI_CHANNEL = 6;             // skips the scan (recommended by Wokwi)
const char* SERVER_HOST = "httpbin.org";  // public test server
const uint16_t SERVER_PORT = 80;

int readingCount = 0;  // number of readings sent so far

void printLinkState() {
  Serial.print("\nEstado del enlace Wi-Fi: ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "CONECTADO" : "DESCONECTADO");
}

void joinWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Ya hay conexion Wi-Fi.");
    return;
  }
  Serial.println("Conectando a Wokwi-GUEST...");
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Conectado. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Error: no se pudo conectar.");
  }
}

void leaveWifi() {
  WiFi.disconnect();
  Serial.println("Enlace Wi-Fi cerrado.");
}

void sendReading() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Error: sin enlace Wi-Fi. Use C primero.");
    return;
  }
  readingCount++;
  WiFiClient client;
  Serial.print("Abriendo TCP a ");
  Serial.print(SERVER_HOST);
  Serial.println(":80");
  if (!client.connect(SERVER_HOST, SERVER_PORT)) {
    Serial.println("Error: no se pudo abrir la conexion TCP.");
    return;
  }
  // HTTP/1.1 request; the reading travels in the query string
  client.print("GET /get?lectura=");
  client.print(readingCount);
  client.print(" HTTP/1.1\r\nHost: ");
  client.print(SERVER_HOST);
  client.print("\r\nConnection: close\r\n\r\n");
  unsigned long start = millis();
  while (!client.available() && millis() - start < 8000) delay(10);
  if (client.available()) {
    Serial.print("Respuesta del servidor: ");
    Serial.println(client.readStringUntil('\n'));  // status line
  } else {
    Serial.println("Error: el servidor no respondio.");
  }
  client.stop();
  Serial.println("Conexion cerrada.");
}

void processCommand(char c) {
  switch (c) {
    case 'C': case 'c': joinWifi(); break;
    case 'I': case 'i': printLinkState(); break;
    case 'S': case 's': sendReading(); break;
    case 'D': case 'd': leaveWifi(); break;
    default:
      Serial.print("Comando invalido: '");
      Serial.print(c);
      Serial.println("'. Use C, I, S o D. El estado del enlace no cambia.");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  Serial.println("Listo. Comandos: C=conectar, I=estado, S=enviar, D=desconectar");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') continue;
    processCommand(c);
  }
}
