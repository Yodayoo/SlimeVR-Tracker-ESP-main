/*
 * Web-based Diagnostic Tool for GY-601N1
 *
 * Features:
 * - I2C bus scanning with register testing
 * - UART monitoring with WitMotion protocol detection
 * - Web GUI for easy visualization
 *
 * Setup:
 * 1. Upload firmware: pio run -t upload
 * 2. Upload web files: pio run -t uploadfs
 * 3. Connect to WiFi AP: "GY601-Diagnostic" (password: diagnose123)
 * 4. Open browser: http://192.168.4.1
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <Wire.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>

// WiFi AP settings
const char* AP_SSID = "GY601-Diagnostic";
const char* AP_PASS = "diagnose123";

// I2C pins
#define SDA_PIN D2  // GPIO4
#define SCL_PIN D1  // GPIO5

// UART pins
#define RX_PIN 16   // D0 (GPIO16) - Connect to GY-601N1 TX
#define TX_PIN 2    // D4 (GPIO2)  - Connect to GY-601N1 RX

// Web server
ESP8266WebServer server(80);

// Software Serial for UART monitoring
SoftwareSerial swSerial;

// UART monitoring state
bool uartMonitoring = false;
uint32_t currentBaud = 9600;
unsigned long uartBytesReceived = 0;
unsigned long uartPacketsDetected = 0;
String uartOutputBuffer = "";
const int MAX_UART_BUFFER = 4000;

// UART packet detection
#define WITMOTION_HEADER 0x55
uint8_t uartBuffer[256];
int uartBufferIndex = 0;

// Read I2C register
uint8_t readRegister(uint8_t deviceAddr, uint8_t regAddr, bool* success) {
  Wire.beginTransmission(deviceAddr);
  Wire.write(regAddr);
  uint8_t error = Wire.endTransmission(false);

  if (error != 0) {
    *success = false;
    return 0x00;
  }

  uint8_t bytesReceived = Wire.requestFrom(deviceAddr, (uint8_t)1);
  if (bytesReceived != 1) {
    *success = false;
    return 0x00;
  }

  *success = true;
  return Wire.read();
}

// API: I2C Scan
void handleI2CScan() {
  StaticJsonDocument<4096> doc;
  JsonArray devices = doc.createNestedArray("devices");

  // Scan I2C bus
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t error = Wire.endTransmission();

    if (error == 0) {
      JsonObject device = devices.createNestedObject();
      device["address"] = addr;

      // Name the device
      if (addr == 0x68) {
        device["name"] = "IMU (ICM-45686/42688/BMI323)";
      } else if (addr == 0x7E) {
        device["name"] = "Magnetometer";
      } else if (addr == 0x0D) {
        device["name"] = "QMC Magnetometer";
      } else {
        device["name"] = "Unknown Device";
      }

      // Test registers
      JsonArray registers = device.createNestedArray("registers");
      bool hasNonZero = false;

      if (addr == 0x68) {
        // IMU registers
        struct { uint8_t addr; const char* name; uint8_t expected; } regs[] = {
          {0x72, "WHO_AM_I (ICM45686)", 0xE9},
          {0x75, "WHO_AM_I (ICM42688)", 0x47},
          {0x00, "WHO_AM_I (BMI323)", 0x43},
          {0x4E, "PWR_MGMT0", 0x00},
          {0x7F, "REG_BANK_SEL", 0x00},
        };

        for (int i = 0; i < 5; i++) {
          bool success;
          uint8_t val = readRegister(addr, regs[i].addr, &success);

          JsonObject reg = registers.createNestedObject();
          reg["addr"] = regs[i].addr;
          reg["name"] = regs[i].name;
          reg["value"] = val;
          reg["expected"] = regs[i].expected;
          reg["success"] = success;

          if (val != 0x00) hasNonZero = true;
        }
      } else if (addr == 0x7E || addr == 0x0D) {
        // Magnetometer registers
        struct { uint8_t addr; const char* name; } regs[] = {
          {0x0D, "CHIP_ID"},
          {0x00, "DATA_X_LSB"},
          {0x06, "STATUS"},
          {0x09, "CONTROL1"},
        };

        for (int i = 0; i < 4; i++) {
          bool success;
          uint8_t val = readRegister(addr, regs[i].addr, &success);

          JsonObject reg = registers.createNestedObject();
          reg["addr"] = regs[i].addr;
          reg["name"] = regs[i].name;
          reg["value"] = val;
          reg["expected"] = 0;
          reg["success"] = success;

          if (val != 0x00) hasNonZero = true;
        }
      } else {
        // Generic device
        for (int i = 0; i < 3; i++) {
          bool success;
          uint8_t val = readRegister(addr, i, &success);

          JsonObject reg = registers.createNestedObject();
          reg["addr"] = i;
          reg["name"] = "Register";
          reg["value"] = val;
          reg["expected"] = 0;
          reg["success"] = success;

          if (val != 0x00) hasNonZero = true;
        }
      }

      device["hasNonZero"] = hasNonZero;
    }
  }

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// Parse WitMotion angle packet
String parseAnglePacket(uint8_t* data) {
  int16_t roll_raw = (int16_t)((data[3] << 8) | data[2]);
  int16_t pitch_raw = (int16_t)((data[5] << 8) | data[4]);
  int16_t yaw_raw = (int16_t)((data[7] << 8) | data[6]);

  float roll = roll_raw / 32768.0 * 180.0;
  float pitch = pitch_raw / 32768.0 * 180.0;
  float yaw = yaw_raw / 32768.0 * 180.0;

  char buf[100];
  sprintf(buf, "<span style='color:#00ff00'>[ANGLE]</span> Roll: %.2f° Pitch: %.2f° Yaw: %.2f°", roll, pitch, yaw);
  return String(buf);
}

// Check for WitMotion packet
void checkForWitMotionPacket() {
  if (uartBufferIndex < 11) return;

  for (int i = 0; i < uartBufferIndex - 10; i++) {
    if (uartBuffer[i] == WITMOTION_HEADER) {
      uint8_t type = uartBuffer[i + 1];

      if (type == 0x53 || type == 0x51 || type == 0x52 || type == 0x54) {
        uartPacketsDetected++;

        uint8_t packet[11];
        for (int j = 0; j < 11; j++) {
          packet[j] = uartBuffer[i + j];
        }

        if (type == 0x53) {
          uartOutputBuffer += parseAnglePacket(packet) + "<br>";
        }

        // Remove processed packet
        uartBufferIndex -= (i + 11);
        if (uartBufferIndex > 0) {
          memmove(uartBuffer, uartBuffer + i + 11, uartBufferIndex);
        }
        return;
      }
    }
  }

  if (uartBufferIndex > 200) {
    uartBufferIndex = 0;
  }
}

// Process UART data
void processUART() {
  if (!uartMonitoring) return;

  while (swSerial.available()) {
    uint8_t byte = swSerial.read();
    uartBytesReceived++;

    // Add to buffer
    if (uartBufferIndex < 256) {
      uartBuffer[uartBufferIndex++] = byte;
    }

    // Add to output display (hex format)
    char hexStr[4];
    sprintf(hexStr, "%02X ", byte);
    uartOutputBuffer += String(hexStr);

    if (uartBytesReceived % 16 == 0) {
      uartOutputBuffer += "<br>";
      checkForWitMotionPacket();
    }

    // Limit buffer size
    if (uartOutputBuffer.length() > MAX_UART_BUFFER) {
      int cutoff = uartOutputBuffer.indexOf("<br>", 500);
      if (cutoff > 0) {
        uartOutputBuffer = uartOutputBuffer.substring(cutoff + 4);
      }
    }
  }
}

// API: Start UART monitoring
void handleUARTStart() {
  if (server.hasArg("baud")) {
    currentBaud = server.arg("baud").toInt();
  }

  swSerial.begin(currentBaud, SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
  uartMonitoring = true;

  StaticJsonDocument<200> doc;
  doc["success"] = true;
  doc["baud"] = currentBaud;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// API: Stop UART monitoring
void handleUARTStop() {
  uartMonitoring = false;
  swSerial.end();

  StaticJsonDocument<200> doc;
  doc["success"] = true;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// API: Clear UART data
void handleUARTClear() {
  uartOutputBuffer = "";
  uartBytesReceived = 0;
  uartPacketsDetected = 0;
  uartBufferIndex = 0;

  StaticJsonDocument<200> doc;
  doc["success"] = true;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// API: Get UART data
void handleUARTData() {
  StaticJsonDocument<6000> doc;
  doc["bytes"] = uartBytesReceived;
  doc["packets"] = uartPacketsDetected;
  doc["baud"] = currentBaud;
  doc["output"] = uartOutputBuffer;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// Serve files from LittleFS
void handleFileRequest() {
  String path = server.uri();
  if (path.endsWith("/")) path += "index.html";

  String contentType = "text/html";
  if (path.endsWith(".css")) contentType = "text/css";
  if (path.endsWith(".js")) contentType = "application/javascript";
  if (path.endsWith(".json")) contentType = "application/json";

  if (LittleFS.exists(path)) {
    File file = LittleFS.open(path, "r");
    server.streamFile(file, contentType);
    file.close();
  } else {
    server.send(404, "text/plain", "File not found");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n\n=== GY-601N1 Web Diagnostic Tool ===\n");

  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Serial.println("[OK] I2C initialized (SDA=D2, SCL=D1)");

  // Initialize filesystem
  if (!LittleFS.begin()) {
    Serial.println("[ERROR] Failed to mount filesystem!");
    Serial.println("Run: pio run -t uploadfs");
  } else {
    Serial.println("[OK] Filesystem mounted");
  }

  // Create WiFi AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress IP = WiFi.softAPIP();

  Serial.println("\n[WiFi AP Started]");
  Serial.print("  SSID: ");
  Serial.println(AP_SSID);
  Serial.print("  Password: ");
  Serial.println(AP_PASS);
  Serial.print("  IP Address: ");
  Serial.println(IP);
  Serial.println("\nOpen your browser and go to: http://192.168.4.1");
  Serial.println("\n===================================\n");

  // Setup web server routes
  server.on("/", handleFileRequest);
  server.on("/index.html", handleFileRequest);
  server.on("/api/i2c/scan", handleI2CScan);
  server.on("/api/uart/start", handleUARTStart);
  server.on("/api/uart/stop", handleUARTStop);
  server.on("/api/uart/clear", handleUARTClear);
  server.on("/api/uart/data", handleUARTData);
  server.onNotFound(handleFileRequest);

  server.begin();
  Serial.println("[OK] Web server started");
}

void loop() {
  server.handleClient();
  processUART();
  yield();
}
