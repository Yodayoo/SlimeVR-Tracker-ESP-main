/*
 * UART Test Tool for GY-601N1 Module
 * Tests if the module outputs data via UART instead of I2C
 *
 * Hardware Setup:
 *   GY-601N1 VCC -> ESP 3.3V
 *   GY-601N1 GND -> ESP GND
 *   GY-601N1 TX  -> ESP D0 (GPIO16/RX2)
 *   GY-601N1 RX  -> ESP D4 (GPIO2/TX2) [optional]
 *
 * The module may use WitMotion protocol:
 *   - Binary data format (not ASCII)
 *   - Typical baud rates: 9600, 115200
 *   - Packet format: 0x55 header + data type + payload
 */

#include <Arduino.h>

// UART pins for ESP8266 (D1 Mini)
#define RX_PIN 16  // D0 - Connect to GY-601N1 TX
#define TX_PIN 2   // D4 - Connect to GY-601N1 RX (optional)

// Test multiple baud rates
const uint32_t BAUD_RATES[] = {9600, 115200, 57600, 19200, 38400};
const int NUM_BAUD_RATES = 5;
int currentBaudIndex = 0;

// WitMotion protocol constants
#define WITMOTION_HEADER 0x55
#define WITMOTION_ACC    0x51  // Acceleration
#define WITMOTION_GYRO   0x52  // Angular velocity
#define WITMOTION_ANGLE  0x53  // Angle
#define WITMOTION_MAG    0x54  // Magnetic field

// Statistics
unsigned long lastDataTime = 0;
unsigned long bytesReceived = 0;
unsigned long packetsDetected = 0;
bool dataReceived = false;

// Buffer for packet detection
#define BUFFER_SIZE 256
uint8_t buffer[BUFFER_SIZE];
int bufferIndex = 0;

// Print a horizontal line
void printLine(char c = '-', int len = 60) {
  for (int i = 0; i < len; i++) Serial.print(c);
  Serial.println();
}

// Parse WitMotion angle packet (0x55 0x53 ...)
void parseAnglePacket(uint8_t* data) {
  // WitMotion angle format:
  // Header(0x55) Type(0x53) Roll_L Roll_H Pitch_L Pitch_H Yaw_L Yaw_H [Checksum]
  // Conversion: angle_deg = (int16_t)((H << 8) | L) / 32768.0 * 180.0

  int16_t roll_raw = (int16_t)((data[3] << 8) | data[2]);
  int16_t pitch_raw = (int16_t)((data[5] << 8) | data[4]);
  int16_t yaw_raw = (int16_t)((data[7] << 8) | data[6]);

  float roll = roll_raw / 32768.0 * 180.0;
  float pitch = pitch_raw / 32768.0 * 180.0;
  float yaw = yaw_raw / 32768.0 * 180.0;

  Serial.print("  [ANGLE] Roll: ");
  Serial.print(roll, 2);
  Serial.print("\u00b0  Pitch: ");
  Serial.print(pitch, 2);
  Serial.print("\u00b0  Yaw: ");
  Serial.print(yaw, 2);
  Serial.println("\u00b0");
}

// Parse WitMotion acceleration packet (0x55 0x51 ...)
void parseAccPacket(uint8_t* data) {
  int16_t ax_raw = (int16_t)((data[3] << 8) | data[2]);
  int16_t ay_raw = (int16_t)((data[5] << 8) | data[4]);
  int16_t az_raw = (int16_t)((data[7] << 8) | data[6]);

  float ax = ax_raw / 32768.0 * 16.0;  // Assuming ±16g range
  float ay = ay_raw / 32768.0 * 16.0;
  float az = az_raw / 32768.0 * 16.0;

  Serial.print("  [ACC] X: ");
  Serial.print(ax, 3);
  Serial.print("g  Y: ");
  Serial.print(ay, 3);
  Serial.print("g  Z: ");
  Serial.print(az, 3);
  Serial.println("g");
}

// Parse WitMotion gyro packet (0x55 0x52 ...)
void parseGyroPacket(uint8_t* data) {
  int16_t gx_raw = (int16_t)((data[3] << 8) | data[2]);
  int16_t gy_raw = (int16_t)((data[5] << 8) | data[4]);
  int16_t gz_raw = (int16_t)((data[7] << 8) | data[6]);

  float gx = gx_raw / 32768.0 * 2000.0;  // Assuming ±2000°/s range
  float gy = gy_raw / 32768.0 * 2000.0;
  float gz = gz_raw / 32768.0 * 2000.0;

  Serial.print("  [GYRO] X: ");
  Serial.print(gx, 2);
  Serial.print("\u00b0/s  Y: ");
  Serial.print(gy, 2);
  Serial.print("\u00b0/s  Z: ");
  Serial.print(gz, 2);
  Serial.println("\u00b0/s");
}

// Check for WitMotion packet in buffer
void checkForPacket() {
  // Need at least 11 bytes for a complete packet
  if (bufferIndex < 11) return;

  // Look for header byte (0x55)
  for (int i = 0; i < bufferIndex - 10; i++) {
    if (buffer[i] == WITMOTION_HEADER) {
      uint8_t type = buffer[i + 1];

      // Check if it's a known packet type
      if (type == WITMOTION_ANGLE || type == WITMOTION_ACC || type == WITMOTION_GYRO || type == WITMOTION_MAG) {
        packetsDetected++;

        // Extract packet
        uint8_t packet[11];
        for (int j = 0; j < 11; j++) {
          packet[j] = buffer[i + j];
        }

        // Parse based on type
        switch (type) {
          case WITMOTION_ANGLE:
            parseAnglePacket(packet);
            break;
          case WITMOTION_ACC:
            parseAccPacket(packet);
            break;
          case WITMOTION_GYRO:
            parseGyroPacket(packet);
            break;
          case WITMOTION_MAG:
            Serial.println("  [MAG] Magnetometer data (not parsed)");
            break;
        }

        // Remove processed packet from buffer
        bufferIndex -= (i + 11);
        if (bufferIndex > 0) {
          memmove(buffer, buffer + i + 11, bufferIndex);
        }
        return;
      }
    }
  }

  // Clean up buffer if it gets too full
  if (bufferIndex > BUFFER_SIZE - 20) {
    bufferIndex = 0;
  }
}

// Print startup header
void printHeader() {
  Serial.println("\n\n");
  printLine('=', 60);
  Serial.println("       UART TEST TOOL - GY-601N1 Module");
  printLine('=', 60);
  Serial.print("  RX Pin: D0 (GPIO16)   Baud: ");
  Serial.println(BAUD_RATES[currentBaudIndex]);
  printLine('=', 60);
  Serial.println();
  Serial.println("  Waiting for UART data from GY-601N1...");
  Serial.println("  (Press 'b' to try next baud rate)");
  Serial.println();
  printLine('-', 60);
}

// Switch to next baud rate
void switchBaudRate() {
  currentBaudIndex = (currentBaudIndex + 1) % NUM_BAUD_RATES;
  Serial2.end();
  delay(100);
  Serial2.begin(BAUD_RATES[currentBaudIndex], SERIAL_8N1, RX_PIN, TX_PIN);

  // Reset stats
  bytesReceived = 0;
  packetsDetected = 0;
  dataReceived = false;
  bufferIndex = 0;
  lastDataTime = 0;

  printHeader();
}

void setup() {
  // Main USB serial for monitoring
  Serial.begin(115200);
  delay(2000);

  // Start with first baud rate
  Serial2.begin(BAUD_RATES[currentBaudIndex], SERIAL_8N1, RX_PIN, TX_PIN);

  printHeader();
}

void loop() {
  unsigned long now = millis();

  // Check for user commands
  if (Serial.available()) {
    char cmd = Serial.read();
    while (Serial.available()) Serial.read();  // Clear buffer

    if (cmd == 'b' || cmd == 'B') {
      Serial.println("\n[INFO] Switching baud rate...\n");
      switchBaudRate();
    }
  }

  // Read UART data
  while (Serial2.available()) {
    uint8_t byte = Serial2.read();
    bytesReceived++;
    lastDataTime = now;

    if (!dataReceived) {
      dataReceived = true;
      Serial.println("[SUCCESS] Data detected on UART!");
      Serial.println();
      printLine('-', 60);
    }

    // Add to buffer for packet detection
    if (bufferIndex < BUFFER_SIZE) {
      buffer[bufferIndex++] = byte;
    }

    // Print hex output
    if (bytesReceived % 16 == 1) {
      Serial.print("  ");
    }
    if (byte < 16) Serial.print("0");
    Serial.print(byte, HEX);
    Serial.print(" ");

    if (bytesReceived % 16 == 0) {
      Serial.println();
      checkForPacket();  // Check after each line
    }
  }

  // Print statistics every 5 seconds if data received
  static unsigned long lastStatsTime = 0;
  if (dataReceived && (now - lastStatsTime > 5000)) {
    lastStatsTime = now;
    Serial.println();
    printLine('-', 60);
    Serial.print("  Stats: ");
    Serial.print(bytesReceived);
    Serial.print(" bytes, ");
    Serial.print(packetsDetected);
    Serial.println(" WitMotion packets detected");
    printLine('-', 60);
    Serial.println();
  }

  // Print "no data" message after 10 seconds of silence
  static unsigned long lastNoDataMsg = 0;
  if (!dataReceived && (now - lastNoDataMsg > 10000)) {
    lastNoDataMsg = now;
    Serial.println("[INFO] No UART data detected yet...");
    Serial.print("       Current baud: ");
    Serial.print(BAUD_RATES[currentBaudIndex]);
    Serial.println(" (press 'b' to try next)");
    Serial.println();
  }

  delay(10);
}
