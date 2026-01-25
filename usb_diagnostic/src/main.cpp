/*
 * USB Diagnostic Tool for GY-601N1
 * Simple serial interface - no WiFi needed!
 *
 * Usage:
 *   1. Upload: pio run -t upload --upload-port COM3
 *   2. Monitor: pio device monitor --port COM3 --baud 115200
 *   3. Press keys to run tests
 */

#include <Arduino.h>
#include <Wire.h>
#include <SoftwareSerial.h>

// I2C pins
#define SDA_PIN D2  // GPIO4
#define SCL_PIN D1  // GPIO5

// UART pins
#define RX_PIN 16   // D0 - Connect to GY-601N1 TX
#define TX_PIN 2    // D4 - Connect to GY-601N1 RX

// UART monitoring
bool uartMonitoring = false;
uint32_t currentBaud = 115200;
unsigned long uartBytes = 0;
unsigned long uartPackets = 0;
unsigned long lastUartData = 0;

// Software Serial for UART monitoring
SoftwareSerial swSerial;

// Colors (ANSI escape codes for terminal)
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_WHITE   "\033[37m"
#define COLOR_BOLD    "\033[1m"
#define BG_RED        "\033[41m"
#define BG_GREEN      "\033[42m"
#define BG_YELLOW     "\033[43m"

// Print formatted line
void printLine(char c = '=', int len = 70) {
  for (int i = 0; i < len; i++) Serial.print(c);
  Serial.println();
}

void printBox(const char* title, const char* color = COLOR_CYAN) {
  Serial.println();
  Serial.print(color);
  printLine('=', 70);
  Serial.print("  ");
  Serial.print(title);
  Serial.println();
  printLine('=', 70);
  Serial.print(COLOR_RESET);
}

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

// Test I2C devices
void testI2C() {
  printBox("I2C BUS SCAN", COLOR_CYAN);
  Serial.println();

  int deviceCount = 0;
  bool imuFound = false, imuWorks = false;
  bool magFound = false, magWorks = false;

  // Scan bus
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      deviceCount++;

      const char* name = "Unknown";
      bool testRegs = false;

      if (addr == 0x68) {
        name = "IMU (ICM-45686/42688/BMI323)";
        imuFound = true;
        testRegs = true;
      } else if (addr == 0x7E) {
        name = "Magnetometer";
        magFound = true;
        testRegs = true;
      }

      // Print device header
      Serial.print(COLOR_BOLD);
      Serial.print("  Device found: ");
      Serial.print(COLOR_GREEN);
      Serial.print("0x");
      if (addr < 16) Serial.print("0");
      Serial.print(addr, HEX);
      Serial.print(COLOR_RESET);
      Serial.print(" - ");
      Serial.println(name);
      Serial.println();

      if (testRegs) {
        // Test registers
        bool hasNonZero = false;

        if (addr == 0x68) {
          // IMU registers
          struct { uint8_t addr; const char* name; uint8_t exp; } regs[] = {
            {0x72, "WHO_AM_I (ICM45686)", 0xE9},
            {0x75, "WHO_AM_I (ICM42688)", 0x47},
            {0x00, "WHO_AM_I (BMI323)", 0x43},
            {0x4E, "PWR_MGMT0", 0x00},
            {0x7F, "REG_BANK_SEL", 0x00},
          };

          Serial.println("  Register Test Results:");
          printLine('-', 70);
          Serial.println("  Register                 Addr    Value   Expected   Status");
          printLine('-', 70);

          for (int i = 0; i < 5; i++) {
            bool success;
            uint8_t val = readRegister(addr, regs[i].addr, &success);

            Serial.print("  ");
            Serial.print(regs[i].name);
            for (int j = strlen(regs[i].name); j < 26; j++) Serial.print(" ");

            Serial.print("0x");
            if (regs[i].addr < 16) Serial.print("0");
            Serial.print(regs[i].addr, HEX);
            Serial.print("    ");

            Serial.print("0x");
            if (val < 16) Serial.print("0");
            Serial.print(val, HEX);
            Serial.print("    ");

            if (regs[i].exp != 0x00) {
              Serial.print("0x");
              if (regs[i].exp < 16) Serial.print("0");
              Serial.print(regs[i].exp, HEX);
              Serial.print("     ");
            } else {
              Serial.print(" -        ");
            }

            if (val != 0x00) {
              hasNonZero = true;
              if (regs[i].exp != 0x00 && val == regs[i].exp) {
                Serial.print(COLOR_GREEN);
                Serial.print("MATCH!");
                Serial.print(COLOR_RESET);
              } else {
                Serial.print(COLOR_YELLOW);
                Serial.print("DATA");
                Serial.print(COLOR_RESET);
              }
            } else {
              if (regs[i].exp != 0x00) {
                Serial.print(COLOR_RED);
                Serial.print("ZERO");
                Serial.print(COLOR_RESET);
              } else {
                Serial.print("-");
              }
            }
            Serial.println();
          }

          imuWorks = hasNonZero;
        } else if (addr == 0x7E) {
          // Test mag registers
          uint8_t regs[] = {0x0D, 0x00, 0x06, 0x09};
          const char* names[] = {"CHIP_ID", "DATA_X_LSB", "STATUS", "CONTROL1"};

          Serial.println("  Register Test Results:");
          printLine('-', 70);

          for (int i = 0; i < 4; i++) {
            bool success;
            uint8_t val = readRegister(addr, regs[i], &success);

            Serial.print("  ");
            Serial.print(names[i]);
            for (int j = strlen(names[i]); j < 20; j++) Serial.print(" ");
            Serial.print("0x");
            if (regs[i] < 16) Serial.print("0");
            Serial.print(regs[i], HEX);
            Serial.print(" = 0x");
            if (val < 16) Serial.print("0");
            Serial.print(val, HEX);

            if (val != 0x00) {
              hasNonZero = true;
              Serial.print(COLOR_GREEN);
              Serial.print(" [DATA]");
              Serial.print(COLOR_RESET);
            } else {
              Serial.print(COLOR_RED);
              Serial.print(" [ZERO]");
              Serial.print(COLOR_RESET);
            }
            Serial.println();
          }

          magWorks = hasNonZero;
        }

        printLine('-', 70);
        Serial.println();

        // Status
        if (hasNonZero) {
          Serial.print(COLOR_GREEN);
          Serial.print(BG_GREEN);
          Serial.print(" PASS ");
          Serial.print(COLOR_RESET);
          Serial.println(" Chip is responding with data!");
        } else {
          Serial.print(COLOR_RED);
          Serial.print(BG_RED);
          Serial.print(" FAIL ");
          Serial.print(COLOR_RESET);
          Serial.println(" All registers return 0x00 - No communication!");
        }
        Serial.println();
      }
    }
  }

  // Summary
  printBox("DIAGNOSIS", COLOR_YELLOW);
  Serial.println();

  if (deviceCount == 0) {
    Serial.print(COLOR_RED);
    Serial.println("  [X] No I2C devices found!");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  What to check:");
    Serial.println("    - VCC connected to 3.3V (not 5V)");
    Serial.println("    - GND connected to GND");
    Serial.println("    - SDA connected to D2 (GPIO4)");
    Serial.println("    - SCL connected to D1 (GPIO5)");
    Serial.println("    - Module has power");
    Serial.println();
  } else if (imuWorks) {
    Serial.print(COLOR_GREEN);
    Serial.println("  [✓] IMU is communicating correctly!");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  Next step:");
    Serial.println("    The hardware is fine. If SlimeVR firmware doesn't work,");
    Serial.println("    the issue is in the firmware configuration, not hardware.");
    Serial.println();
  } else if (imuFound && !imuWorks && magFound && !magWorks) {
    Serial.print(COLOR_YELLOW);
    Serial.println("  [!] MODULE-LEVEL I2C PROBLEM");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  Problem:");
    Serial.println("    Both IMU (0x68) and Magnetometer (0x7E) are found,");
    Serial.println("    but both return all zeros.");
    Serial.println();
    Serial.println("  Root Cause:");
    Serial.print(COLOR_RED);
    Serial.println("    The GY-601N1 has an onboard GD32E23x MCU that blocks");
    Serial.println("    direct I2C access to the sensors.");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  Solutions:");
    Serial.println("    1. Test UART output (press 'u' to start UART monitor)");
    Serial.println("    2. Replace with bare ICM-45686 breakout board (~$15)");
    Serial.println("    3. Hardware bypass (solder to sensor I2C pads - advanced)");
    Serial.println();
  }

  printLine('=', 70);
}

// UART monitoring
void startUART() {
  Serial.println();
  printBox("UART MONITOR", COLOR_MAGENTA);
  Serial.println();
  Serial.print("  Baud rate: ");
  Serial.println(currentBaud);
  Serial.println("  Listening on D0 (GPIO16)");
  Serial.println();
  Serial.println("  Press 'b' to change baud, 's' to stop, 'c' to clear");
  printLine('-', 70);
  Serial.println();

  swSerial.begin(currentBaud, SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
  uartMonitoring = true;
  uartBytes = 0;
  uartPackets = 0;
  lastUartData = millis();
}

void stopUART() {
  uartMonitoring = false;
  swSerial.end();

  Serial.println();
  printLine('-', 70);
  Serial.print(COLOR_YELLOW);
  Serial.println("  UART monitoring stopped");
  Serial.print(COLOR_RESET);
  Serial.print("  Total bytes received: ");
  Serial.println(uartBytes);
  printLine('=', 70);
}

void changeBaud() {
  const uint32_t bauds[] = {9600, 115200, 57600, 19200, 38400};
  int idx = 0;
  for (int i = 0; i < 5; i++) {
    if (bauds[i] == currentBaud) {
      idx = (i + 1) % 5;
      break;
    }
  }
  currentBaud = bauds[idx];

  if (uartMonitoring) {
    swSerial.end();
    delay(100);
    swSerial.begin(currentBaud, SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
  }

  Serial.println();
  Serial.print(COLOR_CYAN);
  Serial.print("  Baud rate changed to: ");
  Serial.println(currentBaud);
  Serial.print(COLOR_RESET);
}

void processUART() {
  if (!uartMonitoring) return;

  static int lineCount = 0;

  while (swSerial.available()) {
    uint8_t byte = swSerial.read();
    uartBytes++;
    lastUartData = millis();

    if (uartBytes == 1) {
      Serial.print(COLOR_GREEN);
      Serial.println("  [SUCCESS] UART data detected!");
      Serial.print(COLOR_RESET);
      Serial.println();
    }

    // Print hex
    if (byte < 16) Serial.print("0");
    Serial.print(byte, HEX);
    Serial.print(" ");

    lineCount++;
    if (lineCount >= 16) {
      Serial.println();
      lineCount = 0;
    }
  }

  // Print status every 10 seconds
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus > 10000) {
    lastStatus = millis();

    if (uartBytes == 0) {
      Serial.println();
      Serial.print(COLOR_YELLOW);
      Serial.print("  [Waiting...] No data yet. Current baud: ");
      Serial.print(currentBaud);
      Serial.println(" - Press 'b' to try next baud rate");
      Serial.print(COLOR_RESET);
    } else {
      Serial.println();
      Serial.print(COLOR_CYAN);
      Serial.print("  [Stats] Bytes: ");
      Serial.print(uartBytes);
      Serial.print(" | Baud: ");
      Serial.print(currentBaud);
      Serial.println(COLOR_RESET);
    }
  }
}

void showMenu() {
  Serial.println("\n\n\n");
  printLine('=', 70);
  Serial.print(COLOR_BOLD);
  Serial.print(COLOR_CYAN);
  Serial.println("        GY-601N1 DIAGNOSTIC TOOL - USB MODE");
  Serial.print(COLOR_RESET);
  printLine('=', 70);
  Serial.println();
  Serial.println("  Hardware:");
  Serial.println("    SDA: D2 (GPIO4)   SCL: D1 (GPIO5)   I2C: 100kHz");
  Serial.println("    RX:  D0 (GPIO16)  TX:  D4 (GPIO2)   UART: Variable");
  Serial.println();
  printLine('-', 70);
  Serial.println();
  Serial.print(COLOR_GREEN);
  Serial.println("  MENU:");
  Serial.print(COLOR_RESET);
  Serial.println("    [i] - Run I2C diagnostic test");
  Serial.println("    [u] - Start UART monitor");
  Serial.println("    [b] - Change UART baud rate (when monitoring)");
  Serial.println("    [s] - Stop UART monitor");
  Serial.println("    [c] - Clear screen");
  Serial.println("    [h] - Show this menu");
  Serial.println();
  printLine('=', 70);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  // Init I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  showMenu();
}

void loop() {
  // Handle commands
  if (Serial.available()) {
    char cmd = Serial.read();
    while (Serial.available()) Serial.read();  // Clear buffer

    switch (cmd) {
      case 'i':
      case 'I':
        if (uartMonitoring) stopUART();
        testI2C();
        break;

      case 'u':
      case 'U':
        if (!uartMonitoring) startUART();
        break;

      case 's':
      case 'S':
        if (uartMonitoring) stopUART();
        break;

      case 'b':
      case 'B':
        changeBaud();
        break;

      case 'c':
      case 'C':
        Serial.write(27);    // ESC
        Serial.print("[2J"); // Clear screen
        Serial.write(27);
        Serial.print("[H");  // Home cursor
        showMenu();
        break;

      case 'h':
      case 'H':
        showMenu();
        break;
    }
  }

  processUART();
  delay(10);
}
