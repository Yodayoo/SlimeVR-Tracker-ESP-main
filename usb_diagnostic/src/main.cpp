/*
 * USB Diagnostic Tool for GY-601N1 - ENHANCED VERSION
 * Now with active communication testing!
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

// UART pins - we'll test both directions
#define RX_PIN 16   // D0 - Connect to GY-601N1 TX
#define TX_PIN 2    // D4 - Connect to GY-601N1 RX

// UART monitoring
bool uartMonitoring = false;
uint32_t currentBaud = 115200;
unsigned long uartBytes = 0;
unsigned long uartPackets = 0;
unsigned long lastUartData = 0;
bool swapPins = false;  // For testing TX/RX swap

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

// Write I2C register
bool writeRegister(uint8_t deviceAddr, uint8_t regAddr, uint8_t value) {
  Wire.beginTransmission(deviceAddr);
  Wire.write(regAddr);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

// Write multiple bytes to I2C
bool writeBytes(uint8_t deviceAddr, uint8_t* data, uint8_t len) {
  Wire.beginTransmission(deviceAddr);
  for (int i = 0; i < len; i++) {
    Wire.write(data[i]);
  }
  return Wire.endTransmission() == 0;
}

// Send UART command and wait for response
void sendUARTCommand(const uint8_t* cmd, uint8_t len, const char* description) {
  Serial.print("  Sending: ");
  Serial.print(description);
  Serial.print(" [");
  for (int i = 0; i < len; i++) {
    if (cmd[i] < 16) Serial.print("0");
    Serial.print(cmd[i], HEX);
    if (i < len - 1) Serial.print(" ");
  }
  Serial.println("]");

  // Send command
  for (int i = 0; i < len; i++) {
    swSerial.write(cmd[i]);
  }
  swSerial.flush();

  // Wait for response
  delay(100);

  int responseBytes = 0;
  Serial.print("  Response: ");
  unsigned long start = millis();
  while (millis() - start < 500) {
    if (swSerial.available()) {
      uint8_t b = swSerial.read();
      if (b < 16) Serial.print("0");
      Serial.print(b, HEX);
      Serial.print(" ");
      responseBytes++;
      start = millis();  // Reset timeout on data
    }
    delay(1);
  }

  if (responseBytes == 0) {
    Serial.print(COLOR_YELLOW);
    Serial.print("No response");
    Serial.print(COLOR_RESET);
  } else {
    Serial.print(COLOR_GREEN);
    Serial.print("(");
    Serial.print(responseBytes);
    Serial.print(" bytes)");
    Serial.print(COLOR_RESET);
  }
  Serial.println();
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

// Test WitMotion UART commands
void testWitMotionUART() {
  printBox("WITMOTION UART COMMAND TEST", COLOR_MAGENTA);
  Serial.println();
  Serial.println("  Testing various WitMotion/IMU UART protocols...");
  Serial.println();

  // Test at different baud rates
  uint32_t bauds[] = {9600, 115200, 57600, 38400, 19200};
  const char* baudNames[] = {"9600", "115200", "57600", "38400", "19200"};

  for (int b = 0; b < 5; b++) {
    Serial.print(COLOR_CYAN);
    Serial.print("  === Testing at ");
    Serial.print(baudNames[b]);
    Serial.println(" baud ===");
    Serial.print(COLOR_RESET);

    // Initialize serial at this baud
    swSerial.end();
    delay(50);
    swSerial.begin(bauds[b], SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
    delay(100);

    // WitMotion unlock command
    uint8_t witUnlock[] = {0xFF, 0xAA, 0x69, 0x88, 0xB5};
    sendUARTCommand(witUnlock, 5, "WitMotion Unlock");

    // WitMotion read acceleration
    uint8_t witReadAcc[] = {0xFF, 0xAA, 0x27, 0x51, 0x00};
    sendUARTCommand(witReadAcc, 5, "WitMotion Read Acc");

    // WitMotion restart
    uint8_t witRestart[] = {0xFF, 0xAA, 0x00, 0x01, 0x00};
    sendUARTCommand(witRestart, 5, "WitMotion Restart");

    // Generic query commands
    uint8_t query1[] = {0x68, 0x04, 0x00, 0x04, 0x08};
    sendUARTCommand(query1, 5, "Generic Query 1");

    // Simple ping
    uint8_t ping[] = {0xAA, 0x55};
    sendUARTCommand(ping, 2, "AA 55 Ping");

    // Single byte tests
    uint8_t single1[] = {0x00};
    sendUARTCommand(single1, 1, "Single 0x00");

    uint8_t single2[] = {0xFF};
    sendUARTCommand(single2, 1, "Single 0xFF");

    Serial.println();
  }

  // Now test with swapped TX/RX
  Serial.print(COLOR_YELLOW);
  Serial.println("  === Testing with SWAPPED TX/RX pins ===");
  Serial.print(COLOR_RESET);
  Serial.println("  (In case TX/RX are labeled backwards on module)");
  Serial.println();

  swSerial.end();
  delay(50);
  // Swap: TX_PIN becomes RX, RX_PIN becomes TX
  swSerial.begin(9600, SWSERIAL_8N1, TX_PIN, RX_PIN, false, 256);
  delay(100);

  uint8_t witUnlock[] = {0xFF, 0xAA, 0x69, 0x88, 0xB5};
  sendUARTCommand(witUnlock, 5, "WitMotion Unlock (swapped)");

  uint8_t ping[] = {0xAA, 0x55};
  sendUARTCommand(ping, 2, "AA 55 Ping (swapped)");

  swSerial.end();

  printLine('=', 70);
  Serial.println();
}

// Test I2C write operations
void testI2CWrite() {
  printBox("I2C WRITE TEST", COLOR_CYAN);
  Serial.println();
  Serial.println("  Attempting to wake up sensors via I2C writes...");
  Serial.println();

  uint8_t addrs[] = {0x68, 0x69, 0x7E};
  const char* names[] = {"IMU (0x68)", "IMU alt (0x69)", "Mag (0x7E)"};

  for (int a = 0; a < 3; a++) {
    uint8_t addr = addrs[a];

    // Check if device exists
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) {
      continue;
    }

    Serial.print(COLOR_BOLD);
    Serial.print("  Testing ");
    Serial.print(names[a]);
    Serial.println(COLOR_RESET);
    printLine('-', 50);

    // ICM-45686 wake sequence
    Serial.println("  ICM-45686 power-on sequence:");

    // Write to PWR_MGMT0 (0x4E) - turn on accel and gyro
    Serial.print("    PWR_MGMT0 = 0x0F: ");
    if (writeRegister(addr, 0x4E, 0x0F)) {
      Serial.print(COLOR_GREEN);
      Serial.println("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println("NACK");
      Serial.print(COLOR_RESET);
    }
    delay(50);

    // Write to DEVICE_CONFIG (0x11) - soft reset
    Serial.print("    DEVICE_CONFIG = 0x01 (reset): ");
    if (writeRegister(addr, 0x11, 0x01)) {
      Serial.print(COLOR_GREEN);
      Serial.println("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println("NACK");
      Serial.print(COLOR_RESET);
    }
    delay(100);

    // Write to PWR_MGMT0 again after reset
    Serial.print("    PWR_MGMT0 = 0x0F (after reset): ");
    if (writeRegister(addr, 0x4E, 0x0F)) {
      Serial.print(COLOR_GREEN);
      Serial.println("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println("NACK");
      Serial.print(COLOR_RESET);
    }
    delay(50);

    // Now try reading WHO_AM_I
    bool success;
    uint8_t whoami = readRegister(addr, 0x72, &success);
    Serial.print("    WHO_AM_I (0x72) after wake: ");
    Serial.print("0x");
    if (whoami < 16) Serial.print("0");
    Serial.print(whoami, HEX);
    if (whoami == 0xE9) {
      Serial.print(COLOR_GREEN);
      Serial.println(" - SUCCESS! ICM-45686 responding!");
      Serial.print(COLOR_RESET);
    } else if (whoami != 0x00) {
      Serial.print(COLOR_YELLOW);
      Serial.println(" - Got data (not expected value)");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println(" - Still zero");
      Serial.print(COLOR_RESET);
    }

    // Try ICM-42688 style
    Serial.println();
    Serial.println("  ICM-42688 power-on sequence:");

    // Bank select
    Serial.print("    REG_BANK_SEL = 0x00: ");
    if (writeRegister(addr, 0x76, 0x00)) {
      Serial.print(COLOR_GREEN);
      Serial.println("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println("NACK");
      Serial.print(COLOR_RESET);
    }

    // PWR_MGMT0 for ICM-42688
    Serial.print("    PWR_MGMT0 = 0x0F: ");
    if (writeRegister(addr, 0x4E, 0x0F)) {
      Serial.print(COLOR_GREEN);
      Serial.println("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println("NACK");
      Serial.print(COLOR_RESET);
    }
    delay(50);

    whoami = readRegister(addr, 0x75, &success);
    Serial.print("    WHO_AM_I (0x75) after wake: ");
    Serial.print("0x");
    if (whoami < 16) Serial.print("0");
    Serial.print(whoami, HEX);
    if (whoami == 0x47) {
      Serial.print(COLOR_GREEN);
      Serial.println(" - SUCCESS! ICM-42688 responding!");
      Serial.print(COLOR_RESET);
    } else if (whoami != 0x00) {
      Serial.print(COLOR_YELLOW);
      Serial.println(" - Got data (not expected value)");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.println(" - Still zero");
      Serial.print(COLOR_RESET);
    }

    // Try writing arbitrary values and reading back
    Serial.println();
    Serial.println("  Write-readback test:");

    // Try a scratch register or user register
    uint8_t testRegs[] = {0x7F, 0x76, 0x4E};
    const char* testNames[] = {"0x7F", "0x76", "0x4E"};
    uint8_t testVals[] = {0x55, 0xAA, 0x0F};

    for (int i = 0; i < 3; i++) {
      bool origSuccess;
      uint8_t origVal = readRegister(addr, testRegs[i], &origSuccess);

      writeRegister(addr, testRegs[i], testVals[i]);
      delay(10);

      bool newSuccess;
      uint8_t newVal = readRegister(addr, testRegs[i], &newSuccess);

      Serial.print("    Reg ");
      Serial.print(testNames[i]);
      Serial.print(": wrote 0x");
      if (testVals[i] < 16) Serial.print("0");
      Serial.print(testVals[i], HEX);
      Serial.print(", read back 0x");
      if (newVal < 16) Serial.print("0");
      Serial.print(newVal, HEX);

      if (newVal == testVals[i]) {
        Serial.print(COLOR_GREEN);
        Serial.println(" - MATCH!");
        Serial.print(COLOR_RESET);
      } else if (newVal != origVal && newVal != 0x00) {
        Serial.print(COLOR_YELLOW);
        Serial.println(" - Changed but different");
        Serial.print(COLOR_RESET);
      } else {
        Serial.print(COLOR_RED);
        Serial.println(" - No change");
        Serial.print(COLOR_RESET);
      }
    }

    Serial.println();
  }

  // Try unknown GD32 MCU commands
  Serial.print(COLOR_YELLOW);
  Serial.println("  === Testing GD32 MCU proprietary commands ===");
  Serial.print(COLOR_RESET);

  Wire.beginTransmission(0x68);
  if (Wire.endTransmission() == 0) {
    // Try sending multi-byte commands that might wake up the MCU
    Serial.println("  Trying multi-byte command sequences to 0x68:");

    // Command: start streaming
    uint8_t cmd1[] = {0x00, 0x01};
    Serial.print("    [0x00 0x01]: ");
    if (writeBytes(0x68, cmd1, 2)) {
      Serial.println("ACK");
    } else {
      Serial.println("NACK");
    }

    uint8_t cmd2[] = {0xFF, 0x01};
    Serial.print("    [0xFF 0x01]: ");
    if (writeBytes(0x68, cmd2, 2)) {
      Serial.println("ACK");
    } else {
      Serial.println("NACK");
    }

    uint8_t cmd3[] = {0xAA, 0x55};
    Serial.print("    [0xAA 0x55]: ");
    if (writeBytes(0x68, cmd3, 2)) {
      Serial.println("ACK");
    } else {
      Serial.println("NACK");
    }

    // Read a bunch of registers to see if anything changed
    Serial.println();
    Serial.println("  Reading first 16 registers after commands:");
    Serial.print("    ");
    for (int r = 0; r < 16; r++) {
      bool s;
      uint8_t v = readRegister(0x68, r, &s);
      if (v < 16) Serial.print("0");
      Serial.print(v, HEX);
      Serial.print(" ");
    }
    Serial.println();
  }

  printLine('=', 70);
  Serial.println();
}

// BRUTE FORCE: Read all 256 I2C registers
void bruteForceI2CRegisters() {
  printBox("BRUTE FORCE: I2C REGISTER DUMP", COLOR_MAGENTA);
  Serial.println();

  uint8_t addrs[] = {0x68, 0x7E};
  const char* names[] = {"0x68 (IMU/MCU)", "0x7E (Mag)"};

  for (int a = 0; a < 2; a++) {
    Wire.beginTransmission(addrs[a]);
    if (Wire.endTransmission() != 0) continue;

    Serial.print(COLOR_CYAN);
    Serial.print("  Device ");
    Serial.print(names[a]);
    Serial.println(" - All 256 registers:");
    Serial.print(COLOR_RESET);
    Serial.println();

    Serial.print("       ");
    for (int c = 0; c < 16; c++) {
      Serial.print(" ");
      if (c < 16) Serial.print("0");
      Serial.print(c, HEX);
    }
    Serial.println();
    Serial.print("      ");
    for (int c = 0; c < 16; c++) Serial.print(" --");
    Serial.println();

    int nonZeroCount = 0;
    uint8_t allRegs[256];

    for (int row = 0; row < 16; row++) {
      Serial.print("  ");
      if (row < 1) Serial.print("0");
      Serial.print(row, HEX);
      Serial.print("0: ");

      for (int col = 0; col < 16; col++) {
        uint8_t reg = row * 16 + col;
        bool success;
        uint8_t val = readRegister(addrs[a], reg, &success);
        allRegs[reg] = val;

        if (val != 0x00) {
          nonZeroCount++;
          Serial.print(COLOR_GREEN);
        }
        if (val < 16) Serial.print("0");
        Serial.print(val, HEX);
        if (val != 0x00) {
          Serial.print(COLOR_RESET);
        }
        Serial.print(" ");
      }
      Serial.println();
    }

    Serial.println();
    if (nonZeroCount > 0) {
      Serial.print(COLOR_GREEN);
      Serial.print("  Found ");
      Serial.print(nonZeroCount);
      Serial.println(" non-zero registers!");
      Serial.print(COLOR_RESET);

      Serial.println("  Non-zero registers:");
      for (int r = 0; r < 256; r++) {
        if (allRegs[r] != 0x00) {
          Serial.print("    0x");
          if (r < 16) Serial.print("0");
          Serial.print(r, HEX);
          Serial.print(" = 0x");
          if (allRegs[r] < 16) Serial.print("0");
          Serial.print(allRegs[r], HEX);
          Serial.print(" (");
          Serial.print(allRegs[r]);
          Serial.println(")");
        }
      }
    } else {
      Serial.print(COLOR_RED);
      Serial.println("  All 256 registers return 0x00");
      Serial.print(COLOR_RESET);
    }
    Serial.println();
  }

  printLine('=', 70);
}

// BRUTE FORCE: Try magic I2C unlock sequences
void bruteForceI2CUnlock() {
  printBox("BRUTE FORCE: I2C MAGIC SEQUENCES", COLOR_MAGENTA);
  Serial.println();

  Serial.println("  Trying common unlock/wake sequences on 0x68...");
  Serial.println();

  // Common magic sequences used in various IMUs/sensors
  struct {
    uint8_t data[8];
    uint8_t len;
    const char* name;
  } sequences[] = {
    {{0x00, 0x00}, 2, "Reset [00 00]"},
    {{0x00, 0x01}, 2, "Start [00 01]"},
    {{0x00, 0x80}, 2, "Enable [00 80]"},
    {{0xFF, 0xAA, 0x69, 0x88, 0xB5}, 5, "WitMotion Unlock"},
    {{0xFF, 0xAA, 0x52}, 3, "WitMotion Reset"},
    {{0xAA, 0x55}, 2, "Sync AA55"},
    {{0x55, 0xAA}, 2, "Sync 55AA"},
    {{0xA5, 0x5A}, 2, "Sync A55A"},
    {{0x5A, 0xA5}, 2, "Sync 5AA5"},
    {{0xFE, 0x00}, 2, "FE command"},
    {{0x7F, 0x00}, 2, "Bank select 0"},
    {{0x7F, 0x20}, 2, "Bank select 1"},
    {{0x11, 0x00}, 2, "Config clear"},
    {{0x11, 0x01}, 2, "Soft reset"},
    {{0x4E, 0x0F}, 2, "Power on all"},
    {{0x4E, 0x1F}, 2, "Power on + LN"},
    {{0x20, 0x00}, 2, "FIFO config"},
    {{0x01, 0x00, 0x00, 0x00}, 4, "4-byte cmd"},
    {{0x68, 0x00, 0x00, 0x00}, 4, "Addr echo cmd"},
  };

  int numSeq = sizeof(sequences) / sizeof(sequences[0]);

  for (int i = 0; i < numSeq; i++) {
    Serial.print("  ");
    Serial.print(sequences[i].name);
    Serial.print(": ");

    if (writeBytes(0x68, sequences[i].data, sequences[i].len)) {
      Serial.print(COLOR_GREEN);
      Serial.print("ACK");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_RED);
      Serial.print("NACK");
      Serial.print(COLOR_RESET);
    }

    delay(50);

    // Check if WHO_AM_I changed
    bool s;
    uint8_t whoami = readRegister(0x68, 0x72, &s);
    Serial.print(" -> WHO_AM_I=0x");
    if (whoami < 16) Serial.print("0");
    Serial.print(whoami, HEX);

    if (whoami == 0xE9) {
      Serial.print(COLOR_GREEN);
      Serial.print(" SUCCESS!");
      Serial.print(COLOR_RESET);
    } else if (whoami != 0x00) {
      Serial.print(COLOR_YELLOW);
      Serial.print(" CHANGED!");
      Serial.print(COLOR_RESET);
    }
    Serial.println();
  }

  Serial.println();
  printLine('=', 70);
}

// BRUTE FORCE: UART single-byte command scan
void bruteForceUARTCommands() {
  printBox("BRUTE FORCE: UART COMMAND SCAN", COLOR_MAGENTA);
  Serial.println();

  uint32_t bauds[] = {9600, 115200, 4800, 2400, 230400, 256000, 460800, 500000};
  int numBauds = 8;

  for (int b = 0; b < numBauds; b++) {
    Serial.print(COLOR_CYAN);
    Serial.print("  Testing at ");
    Serial.print(bauds[b]);
    Serial.println(" baud - sending 0x00-0xFF...");
    Serial.print(COLOR_RESET);

    swSerial.end();
    delay(50);
    swSerial.begin(bauds[b], SWSERIAL_8N1, RX_PIN, TX_PIN, false, 512);
    delay(100);

    // Clear any pending data
    while (swSerial.available()) swSerial.read();

    int responsesFound = 0;

    // Send each byte and check for response
    for (int cmd = 0; cmd < 256; cmd++) {
      swSerial.write((uint8_t)cmd);
      delay(20);

      if (swSerial.available()) {
        if (responsesFound == 0) {
          Serial.println();
          Serial.print(COLOR_GREEN);
          Serial.println("  RESPONSES FOUND!");
          Serial.print(COLOR_RESET);
        }

        Serial.print("    Sent 0x");
        if (cmd < 16) Serial.print("0");
        Serial.print(cmd, HEX);
        Serial.print(" -> Response: ");

        while (swSerial.available()) {
          uint8_t resp = swSerial.read();
          if (resp < 16) Serial.print("0");
          Serial.print(resp, HEX);
          Serial.print(" ");
          responsesFound++;
        }
        Serial.println();
      }

      // Show progress every 64 bytes
      if (cmd % 64 == 63) {
        Serial.print("    Progress: ");
        Serial.print(cmd + 1);
        Serial.print("/256 commands tested");
        if (responsesFound > 0) {
          Serial.print(" (");
          Serial.print(responsesFound);
          Serial.print(" responses)");
        }
        Serial.println();
      }
    }

    if (responsesFound > 0) {
      Serial.print(COLOR_GREEN);
      Serial.print("  Found ");
      Serial.print(responsesFound);
      Serial.println(" response bytes at this baud rate!");
      Serial.print(COLOR_RESET);
    } else {
      Serial.println("    No responses at this baud rate.");
    }
    Serial.println();
  }

  swSerial.end();
  printLine('=', 70);
}

// BRUTE FORCE: Monitor for spontaneous UART output
void monitorSpontaneousUART() {
  printBox("MONITOR: SPONTANEOUS UART OUTPUT", COLOR_MAGENTA);
  Serial.println();
  Serial.println("  Monitoring for any spontaneous output from module...");
  Serial.println("  This will test multiple baud rates for 3 seconds each.");
  Serial.println("  Press any key to stop early.");
  Serial.println();

  uint32_t bauds[] = {9600, 115200, 57600, 38400, 19200, 4800, 230400, 256000};
  const char* baudNames[] = {"9600", "115200", "57600", "38400", "19200", "4800", "230400", "256000"};
  int numBauds = 8;

  for (int b = 0; b < numBauds; b++) {
    if (Serial.available()) {
      while (Serial.available()) Serial.read();
      Serial.println("  Stopped by user.");
      break;
    }

    Serial.print(COLOR_CYAN);
    Serial.print("  Listening at ");
    Serial.print(baudNames[b]);
    Serial.print(" baud for 3 seconds... ");
    Serial.print(COLOR_RESET);

    swSerial.end();
    delay(50);
    swSerial.begin(bauds[b], SWSERIAL_8N1, RX_PIN, TX_PIN, false, 512);
    delay(50);

    // Clear buffer
    while (swSerial.available()) swSerial.read();

    unsigned long start = millis();
    int bytesReceived = 0;
    uint8_t buffer[64];

    while (millis() - start < 3000) {
      if (Serial.available()) break;

      if (swSerial.available()) {
        uint8_t b = swSerial.read();
        if (bytesReceived < 64) {
          buffer[bytesReceived] = b;
        }
        bytesReceived++;
      }
      delay(1);
    }

    if (bytesReceived > 0) {
      Serial.print(COLOR_GREEN);
      Serial.print("GOT DATA! ");
      Serial.print(bytesReceived);
      Serial.println(" bytes:");
      Serial.print(COLOR_RESET);
      Serial.print("    ");
      for (int i = 0; i < min(bytesReceived, 64); i++) {
        if (buffer[i] < 16) Serial.print("0");
        Serial.print(buffer[i], HEX);
        Serial.print(" ");
        if ((i + 1) % 16 == 0) {
          Serial.println();
          Serial.print("    ");
        }
      }
      Serial.println();
    } else {
      Serial.println("Nothing.");
    }
  }

  swSerial.end();
  Serial.println();
  printLine('=', 70);
}

// Stability test - read same register many times
void stabilityTest() {
  printBox("STABILITY TEST: SINGLE REGISTER READS", COLOR_YELLOW);
  Serial.println();
  Serial.println("  Reading each register 50 times to find STABLE data...");
  Serial.println("  (Filtering out noise - only showing registers with >25 hits)");
  Serial.println();

  // Slow down I2C
  Wire.setClock(50000);  // 50kHz instead of 100kHz
  Serial.println("  I2C clock reduced to 50kHz for stability");
  Serial.println();

  struct RegStats {
    uint8_t addr;
    uint8_t mostCommonValue;
    uint8_t hitCount;
    bool isStable;
  };

  RegStats stableRegs[20];
  int numStable = 0;

  for (int reg = 0; reg < 256 && numStable < 20; reg++) {
    // Read this register 50 times
    uint8_t values[256] = {0};  // Count occurrences of each value

    for (int i = 0; i < 50; i++) {
      bool s;
      uint8_t val = readRegister(0x68, reg, &s);
      values[val]++;
      delay(1);  // Yield to system
      yield();   // Extra yield for watchdog
    }

    // Find most common non-zero value
    uint8_t mostCommon = 0;
    uint8_t maxCount = 0;

    for (int v = 1; v < 256; v++) {  // Start at 1 to skip zero
      if (values[v] > maxCount) {
        maxCount = values[v];
        mostCommon = v;
      }
    }

    // If a non-zero value appeared > 25 times, it's stable
    if (maxCount > 25) {
      stableRegs[numStable].addr = reg;
      stableRegs[numStable].mostCommonValue = mostCommon;
      stableRegs[numStable].hitCount = maxCount;
      stableRegs[numStable].isStable = (maxCount >= 45);
      numStable++;

      Serial.print("  Found: 0x");
      if (reg < 16) Serial.print("0");
      Serial.print(reg, HEX);
      Serial.print(" = 0x");
      if (mostCommon < 16) Serial.print("0");
      Serial.print(mostCommon, HEX);
      Serial.print(" (");
      Serial.print(maxCount);
      Serial.print("/50)");
      if (maxCount >= 45) {
        Serial.print(COLOR_GREEN);
        Serial.print(" STABLE!");
        Serial.print(COLOR_RESET);
      }
      Serial.println();
    }

    // Progress every 32 registers + yield
    if (reg % 32 == 31) {
      Serial.print("  ... scanned ");
      Serial.print(reg + 1);
      Serial.println("/256 registers");
      yield();
    }

    yield();  // Yield after each register
  }

  Serial.println();
  if (numStable > 0) {
    Serial.print(COLOR_GREEN);
    Serial.print("  Found ");
    Serial.print(numStable);
    Serial.println(" stable registers!");
    Serial.print(COLOR_RESET);

    Serial.println();
    Serial.println("  Monitoring stable registers while you MOVE the sensor...");
    Serial.println("  (Move/shake the module for 10 seconds)");
    Serial.println();

    // Header
    Serial.print("  Time  ");
    for (int i = 0; i < numStable; i++) {
      Serial.print(" ");
      if (stableRegs[i].addr < 16) Serial.print("0");
      Serial.print(stableRegs[i].addr, HEX);
    }
    Serial.println();
    printLine('-', 8 + numStable * 4);

    unsigned long start = millis();
    while (millis() - start < 10000) {
      if (Serial.available()) break;

      Serial.print("  ");
      int elapsed = (millis() - start) / 100;
      if (elapsed < 100) Serial.print(" ");
      if (elapsed < 10) Serial.print(" ");
      Serial.print(elapsed);
      Serial.print("  ");

      for (int i = 0; i < numStable; i++) {
        bool s;
        uint8_t val = readRegister(0x68, stableRegs[i].addr, &s);
        Serial.print(" ");
        if (val != stableRegs[i].mostCommonValue) {
          Serial.print(COLOR_YELLOW);
        }
        if (val < 16) Serial.print("0");
        Serial.print(val, HEX);
        if (val != stableRegs[i].mostCommonValue) {
          Serial.print(COLOR_RESET);
        }
      }
      Serial.println();
      delay(200);
    }
  } else {
    Serial.print(COLOR_RED);
    Serial.println("  No stable registers found - MCU is returning noise.");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  Conclusion: The GD32 MCU's I2C slave is not working properly.");
    Serial.println("  This module cannot be used via I2C without hardware bypass.");
  }

  // Restore I2C speed
  Wire.setClock(100000);

  Serial.println();
  printLine('=', 70);
}

// Rapid sampling to catch dynamic data
void rapidSampling() {
  printBox("RAPID SAMPLING: CATCHING DYNAMIC DATA", COLOR_CYAN);
  Serial.println();
  Serial.println("  Rapidly reading all 256 registers 20 times...");
  Serial.println("  Looking for registers that EVER have non-zero values.");
  Serial.println();

  uint8_t everNonZero[256] = {0};
  uint8_t maxValue[256] = {0};
  uint8_t hitCount[256] = {0};

  for (int round = 0; round < 20; round++) {
    Serial.print("  Scan ");
    Serial.print(round + 1);
    Serial.print("/20: ");

    int nonZeroThisRound = 0;

    for (int r = 0; r < 256; r++) {
      bool s;
      uint8_t val = readRegister(0x68, r, &s);

      if (val != 0x00) {
        everNonZero[r] = 1;
        hitCount[r]++;
        if (val > maxValue[r]) maxValue[r] = val;
        nonZeroThisRound++;
      }
    }

    Serial.print(nonZeroThisRound);
    Serial.println(" non-zero registers");

    delay(50);  // Small delay between rounds
  }

  // Summary
  Serial.println();
  Serial.println("  === REGISTERS THAT EVER HAD DATA ===");
  Serial.println();
  Serial.println("  Addr   MaxVal  Hits/20  Notes");
  printLine('-', 50);

  int totalFound = 0;
  for (int r = 0; r < 256; r++) {
    if (everNonZero[r]) {
      totalFound++;
      Serial.print("  0x");
      if (r < 16) Serial.print("0");
      Serial.print(r, HEX);
      Serial.print("   0x");
      if (maxValue[r] < 16) Serial.print("0");
      Serial.print(maxValue[r], HEX);
      Serial.print("     ");
      Serial.print(hitCount[r]);
      Serial.print("/20");

      if (hitCount[r] == 20) {
        Serial.print(COLOR_GREEN);
        Serial.print("   STABLE");
        Serial.print(COLOR_RESET);
      } else if (hitCount[r] >= 10) {
        Serial.print(COLOR_YELLOW);
        Serial.print("   FREQUENT");
        Serial.print(COLOR_RESET);
      } else {
        Serial.print("   sporadic");
      }
      Serial.println();
    }
  }

  Serial.println();
  Serial.print("  Total unique registers with data: ");
  Serial.println(totalFound);

  // Now do a continuous read of just the registers we found
  if (totalFound > 0 && totalFound <= 16) {
    Serial.println();
    Serial.println("  === CONTINUOUS MONITORING (5 seconds) ===");
    Serial.println("  Watching found registers for patterns...");
    Serial.println();

    // Collect the found registers
    uint8_t foundRegs[16];
    int numFound = 0;
    for (int r = 0; r < 256 && numFound < 16; r++) {
      if (everNonZero[r]) {
        foundRegs[numFound++] = r;
      }
    }

    // Print header
    Serial.print("  Time ");
    for (int i = 0; i < numFound; i++) {
      Serial.print(" ");
      if (foundRegs[i] < 16) Serial.print("0");
      Serial.print(foundRegs[i], HEX);
    }
    Serial.println();
    printLine('-', 6 + numFound * 4);

    unsigned long startTime = millis();
    int sampleNum = 0;

    while (millis() - startTime < 5000) {
      if (Serial.available()) break;  // Allow early exit

      Serial.print("  ");
      Serial.print((millis() - startTime));
      Serial.print("ms");

      for (int i = 0; i < numFound; i++) {
        bool s;
        uint8_t val = readRegister(0x68, foundRegs[i], &s);
        Serial.print(" ");
        if (val != 0x00) Serial.print(COLOR_GREEN);
        if (val < 16) Serial.print("0");
        Serial.print(val, HEX);
        if (val != 0x00) Serial.print(COLOR_RESET);
      }
      Serial.println();

      sampleNum++;
      delay(100);
    }
  }

  Serial.println();
  printLine('=', 70);
}

// Deep analysis of discovered registers
void analyzeDiscoveredRegisters() {
  printBox("DEEP ANALYSIS: DISCOVERED REGISTERS", COLOR_CYAN);
  Serial.println();

  // The registers we found with non-zero values
  uint8_t interestingRegs[] = {0x0F, 0x2A, 0x67, 0x82, 0xC1, 0xCA, 0xD3, 0xDC};
  int numRegs = 8;

  // Also check registers around the interesting ones
  Serial.println("  [1] Checking if registers change over time (live data?)");
  Serial.println("      Reading 5 times with 500ms delay...");
  Serial.println();

  Serial.print("      Reg:  ");
  for (int i = 0; i < numRegs; i++) {
    Serial.print(" 0x");
    if (interestingRegs[i] < 16) Serial.print("0");
    Serial.print(interestingRegs[i], HEX);
  }
  Serial.println();
  printLine('-', 60);

  uint8_t readings[5][8];
  bool changed[8] = {false};

  for (int t = 0; t < 5; t++) {
    Serial.print("      T");
    Serial.print(t);
    Serial.print(":    ");

    for (int i = 0; i < numRegs; i++) {
      bool s;
      readings[t][i] = readRegister(0x68, interestingRegs[i], &s);

      Serial.print(" 0x");
      if (readings[t][i] < 16) Serial.print("0");
      Serial.print(readings[t][i], HEX);

      if (t > 0 && readings[t][i] != readings[0][i]) {
        changed[i] = true;
        Serial.print("*");
      } else {
        Serial.print(" ");
      }
    }
    Serial.println();
    delay(500);
  }

  Serial.println();
  bool anyChanged = false;
  for (int i = 0; i < numRegs; i++) {
    if (changed[i]) {
      anyChanged = true;
      Serial.print(COLOR_GREEN);
      Serial.print("      0x");
      if (interestingRegs[i] < 16) Serial.print("0");
      Serial.print(interestingRegs[i], HEX);
      Serial.println(" CHANGES! (possible live data)");
      Serial.print(COLOR_RESET);
    }
  }
  if (!anyChanged) {
    Serial.println("      All registers are static (no live data detected)");
  }

  // Try writing to registers
  Serial.println();
  Serial.println("  [2] Testing write capability...");
  Serial.println();

  for (int i = 0; i < numRegs; i++) {
    bool s;
    uint8_t origVal = readRegister(0x68, interestingRegs[i], &s);

    // Try writing inverted value
    uint8_t newVal = ~origVal;
    bool writeOk = writeRegister(0x68, interestingRegs[i], newVal);
    delay(10);

    uint8_t readBack = readRegister(0x68, interestingRegs[i], &s);

    Serial.print("      0x");
    if (interestingRegs[i] < 16) Serial.print("0");
    Serial.print(interestingRegs[i], HEX);
    Serial.print(": orig=0x");
    if (origVal < 16) Serial.print("0");
    Serial.print(origVal, HEX);
    Serial.print(", wrote=0x");
    if (newVal < 16) Serial.print("0");
    Serial.print(newVal, HEX);
    Serial.print(writeOk ? "(ACK)" : "(NACK)");
    Serial.print(", readback=0x");
    if (readBack < 16) Serial.print("0");
    Serial.print(readBack, HEX);

    if (readBack == newVal) {
      Serial.print(COLOR_GREEN);
      Serial.println(" WRITABLE!");
      Serial.print(COLOR_RESET);
    } else if (readBack != origVal) {
      Serial.print(COLOR_YELLOW);
      Serial.println(" PARTIAL");
      Serial.print(COLOR_RESET);
    } else {
      Serial.println(" read-only");
    }

    // Restore original value
    writeRegister(0x68, interestingRegs[i], origVal);
    delay(10);
  }

  // Check adjacent registers
  Serial.println();
  Serial.println("  [3] Scanning adjacent registers for patterns...");
  Serial.println();

  uint8_t checkPoints[] = {0x00, 0x0E, 0x28, 0x65, 0x80, 0xBF, 0xC8, 0xD1, 0xDA};
  int numPoints = 9;

  for (int p = 0; p < numPoints; p++) {
    uint8_t start = checkPoints[p];
    Serial.print("      0x");
    if (start < 16) Serial.print("0");
    Serial.print(start, HEX);
    Serial.print("-0x");
    Serial.print(start + 7, HEX);
    Serial.print(": ");

    for (int r = 0; r < 8; r++) {
      bool s;
      uint8_t val = readRegister(0x68, start + r, &s);
      if (val != 0x00) {
        Serial.print(COLOR_GREEN);
      }
      if (val < 16) Serial.print("0");
      Serial.print(val, HEX);
      if (val != 0x00) {
        Serial.print(COLOR_RESET);
      }
      Serial.print(" ");
    }
    Serial.println();
  }

  // Try specific command sequences
  Serial.println();
  Serial.println("  [4] Trying to unlock more data...");
  Serial.println();

  // Write to 0x0F and see if it changes behavior
  Serial.println("      Writing 0x00 to 0x0F (possible mode register)...");
  writeRegister(0x68, 0x0F, 0x00);
  delay(100);

  Serial.print("      After write - 0x0F=");
  bool s;
  uint8_t v = readRegister(0x68, 0x0F, &s);
  Serial.print("0x");
  if (v < 16) Serial.print("0");
  Serial.print(v, HEX);

  // Check WHO_AM_I style registers
  Serial.print(", 0x72=");
  v = readRegister(0x68, 0x72, &s);
  Serial.print("0x");
  if (v < 16) Serial.print("0");
  Serial.print(v, HEX);

  Serial.print(", 0x75=");
  v = readRegister(0x68, 0x75, &s);
  Serial.print("0x");
  if (v < 16) Serial.print("0");
  Serial.println(v, HEX);

  // Try writing different values to 0x2A
  Serial.println();
  Serial.println("      Testing 0x2A (reads as 0x7F = 127)...");

  uint8_t testVals[] = {0x00, 0x01, 0x80, 0xFF};
  for (int i = 0; i < 4; i++) {
    writeRegister(0x68, 0x2A, testVals[i]);
    delay(50);
    v = readRegister(0x68, 0x2A, &s);
    Serial.print("        Wrote 0x");
    if (testVals[i] < 16) Serial.print("0");
    Serial.print(testVals[i], HEX);
    Serial.print(" -> Read 0x");
    if (v < 16) Serial.print("0");
    Serial.println(v, HEX);
  }

  // Check if any new registers became non-zero
  Serial.println();
  Serial.println("  [5] Re-scanning for any newly activated registers...");

  int newNonZero = 0;
  for (int r = 0; r < 256; r++) {
    bool s;
    uint8_t val = readRegister(0x68, r, &s);
    if (val != 0x00) {
      bool wasKnown = false;
      for (int i = 0; i < numRegs; i++) {
        if (r == interestingRegs[i]) wasKnown = true;
      }
      if (!wasKnown) {
        Serial.print(COLOR_GREEN);
        Serial.print("      NEW: 0x");
        if (r < 16) Serial.print("0");
        Serial.print(r, HEX);
        Serial.print(" = 0x");
        if (val < 16) Serial.print("0");
        Serial.println(val, HEX);
        Serial.print(COLOR_RESET);
        newNonZero++;
      }
    }
  }

  if (newNonZero == 0) {
    Serial.println("      No new registers found.");
  }

  Serial.println();
  printLine('=', 70);
}

// =============================================================
// GEMINI'S SOFTWARE BYPASS METHODS
// =============================================================

// Method 1: WitMotion Protocol Unlock
void witMotionUnlock() {
  printBox("WITMOTION PROTOCOL UNLOCK", COLOR_GREEN);
  Serial.println();
  Serial.println("  Attempting WitMotion unlock sequence via UART...");
  Serial.println("  This may put the GD32 MCU into passthrough mode!");
  Serial.println();

  // The magic unlock sequence
  uint8_t unlockKey[] = {0xFF, 0xAA, 0x69, 0x88, 0xB5};

  // Configuration commands
  uint8_t setRate200Hz[] = {0xFF, 0xAA, 0x03, 0x0B, 0x00};  // 200Hz output
  uint8_t setRateRaw[] = {0xFF, 0xAA, 0x02, 0x0F, 0x00};    // Raw accel+gyro
  uint8_t saveConfig[] = {0xFF, 0xAA, 0x00, 0x00, 0x00};    // Save to flash
  uint8_t sleepCmd[] = {0xFF, 0xAA, 0x22, 0x01, 0x00};      // Sleep MCU (passthrough?)

  uint32_t bauds[] = {9600, 115200, 57600, 38400, 19200, 230400};
  int numBauds = 6;

  for (int b = 0; b < numBauds; b++) {
    Serial.print(COLOR_CYAN);
    Serial.print("  === Testing at ");
    Serial.print(bauds[b]);
    Serial.println(" baud ===");
    Serial.print(COLOR_RESET);

    swSerial.end();
    delay(50);
    swSerial.begin(bauds[b], SWSERIAL_8N1, RX_PIN, TX_PIN, false, 512);
    delay(100);

    // Clear buffer
    while (swSerial.available()) swSerial.read();

    // Step 1: Send unlock key
    Serial.print("    [1] Sending UNLOCK KEY: ");
    for (int i = 0; i < 5; i++) {
      swSerial.write(unlockKey[i]);
      if (unlockKey[i] < 16) Serial.print("0");
      Serial.print(unlockKey[i], HEX);
      Serial.print(" ");
    }
    Serial.println();
    delay(200);

    // Check for response
    int resp = 0;
    Serial.print("        Response: ");
    unsigned long start = millis();
    while (millis() - start < 500) {
      if (swSerial.available()) {
        uint8_t b = swSerial.read();
        if (b < 16) Serial.print("0");
        Serial.print(b, HEX);
        Serial.print(" ");
        resp++;
      }
      yield();
    }
    if (resp > 0) {
      Serial.print(COLOR_GREEN);
      Serial.print("(");
      Serial.print(resp);
      Serial.println(" bytes!)");
      Serial.print(COLOR_RESET);
    } else {
      Serial.println("none");
    }

    // Step 2: Try sleep command (might enable passthrough)
    Serial.print("    [2] Sending SLEEP/PASSTHROUGH cmd: ");
    for (int i = 0; i < 5; i++) {
      swSerial.write(sleepCmd[i]);
    }
    Serial.println("sent");
    delay(200);

    // Step 3: Now check I2C!
    Serial.print("    [3] Checking I2C after unlock... ");

    bool success;
    uint8_t whoami = readRegister(0x68, 0x75, &success);

    Serial.print("WHO_AM_I(0x75) = 0x");
    if (whoami < 16) Serial.print("0");
    Serial.print(whoami, HEX);

    if (whoami == 0xE9 || whoami == 0x47) {
      Serial.print(COLOR_GREEN);
      Serial.println(" *** SUCCESS! SENSOR UNLOCKED! ***");
      Serial.print(COLOR_RESET);
      Serial.println();
      Serial.println("  The WitMotion unlock worked! You can now use I2C directly.");
      swSerial.end();
      printLine('=', 70);
      return;
    } else if (whoami != 0x00) {
      Serial.print(COLOR_YELLOW);
      Serial.println(" - Got data! Partial success?");
      Serial.print(COLOR_RESET);
    } else {
      Serial.println(" - Still blocked");
    }

    // Step 4: Try configuring raw output and listen
    Serial.println("    [4] Configuring raw data output...");
    for (int i = 0; i < 5; i++) swSerial.write(setRateRaw[i]);
    delay(100);
    for (int i = 0; i < 5; i++) swSerial.write(setRate200Hz[i]);
    delay(100);
    for (int i = 0; i < 5; i++) swSerial.write(saveConfig[i]);
    delay(200);

    // Listen for data stream
    Serial.print("    [5] Listening for data stream... ");
    start = millis();
    resp = 0;
    uint8_t buf[32];
    while (millis() - start < 1000 && resp < 32) {
      if (swSerial.available()) {
        buf[resp++] = swSerial.read();
      }
      yield();
    }

    if (resp > 10) {
      Serial.print(COLOR_GREEN);
      Serial.print("GOT ");
      Serial.print(resp);
      Serial.println(" bytes!");
      Serial.print(COLOR_RESET);
      Serial.print("        Data: ");
      for (int i = 0; i < min(resp, 32); i++) {
        if (buf[i] < 16) Serial.print("0");
        Serial.print(buf[i], HEX);
        Serial.print(" ");
      }
      Serial.println();

      // Check for 0x55 header (WitMotion data packet)
      for (int i = 0; i < resp - 1; i++) {
        if (buf[i] == 0x55 && (buf[i+1] == 0x51 || buf[i+1] == 0x52 || buf[i+1] == 0x53)) {
          Serial.print(COLOR_GREEN);
          Serial.println("        *** FOUND WITMOTION DATA PACKETS! ***");
          Serial.print(COLOR_RESET);
          Serial.print("        Packet type: 0x55 0x");
          Serial.print(buf[i+1], HEX);
          if (buf[i+1] == 0x51) Serial.println(" (Acceleration)");
          else if (buf[i+1] == 0x52) Serial.println(" (Gyroscope)");
          else if (buf[i+1] == 0x53) Serial.println(" (Angle/Quaternion)");
          Serial.println();
          Serial.println("  SUCCESS! The module is outputting sensor data via UART!");
          Serial.println("  You can write a SlimeVR UART driver to use this data.");
          swSerial.end();
          printLine('=', 70);
          return;
        }
      }
    } else {
      Serial.println("no data");
    }

    Serial.println();
    yield();
  }

  swSerial.end();
  Serial.println();
  Serial.print(COLOR_YELLOW);
  Serial.println("  WitMotion unlock did not produce results.");
  Serial.println("  Try Method 2: I2C Race Condition");
  Serial.print(COLOR_RESET);
  printLine('=', 70);
}

// Method 2: I2C Race Condition / Timing Attack
void i2cRaceCondition() {
  printBox("I2C RACE CONDITION ATTACK", COLOR_RED);
  Serial.println();
  Serial.println("  Exploiting GD32's ~18.5ms boot time to steal I2C control!");
  Serial.println();
  Serial.println("  IMPORTANT: This works best with a fresh power cycle.");
  Serial.println("  Unplug module VCC, then plug it back in when prompted.");
  Serial.println();

  // Wait for user
  Serial.println("  Press any key when ready (after unplugging module)...");
  while (!Serial.available()) {
    delay(100);
    yield();
  }
  while (Serial.available()) Serial.read();

  Serial.println();
  Serial.println("  NOW PLUG THE MODULE BACK IN!");
  Serial.println("  Starting attack in 1 second...");
  delay(1000);

  Serial.println();
  Serial.println("  Running race condition attack...");
  Serial.println();

  yield();

  // Step 1: Quickly reinitialize I2C at high speed
  Serial.print("  [1] Initializing I2C at 400kHz... ");
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  Serial.println("done");
  yield();

  // Step 2: Aggressively try to read the sensor multiple times
  Serial.print("  [2] Racing to read WHO_AM_I (10 attempts)... ");

  uint8_t whoami = 0;
  int attempts = 0;
  for (attempts = 0; attempts < 10; attempts++) {
    bool success;
    whoami = readRegister(0x68, 0x75, &success);
    if (whoami != 0x00) break;
    delay(2);
    yield();
  }

  Serial.print("0x");
  if (whoami < 16) Serial.print("0");
  Serial.print(whoami, HEX);
  Serial.print(" (attempt ");
  Serial.print(attempts + 1);
  Serial.println(")");

  if (whoami == 0xE9) {
    Serial.print(COLOR_GREEN);
    Serial.println("  *** RACE WON! ICM-45686 ACQUIRED! ***");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  SUCCESS! The timing attack worked!");
    Serial.println("  The ESP8266 now has direct access to the ICM-45686.");
    Serial.println();

    // Try to lock out the GD32 by keeping the sensor busy
    Serial.println("  [3] Attempting to maintain control...");

    int successCount = 0;
    for (int i = 0; i < 20; i++) {
      bool s;
      uint8_t val = readRegister(0x68, 0x75, &s);
      if (val == 0xE9) successCount++;
      delay(50);
      yield();
    }

    Serial.print("      Maintained control for ");
    Serial.print(successCount);
    Serial.println("/20 reads");

    if (successCount > 15) {
      Serial.print(COLOR_GREEN);
      Serial.println("      Control is STABLE!");
      Serial.print(COLOR_RESET);
    } else {
      Serial.print(COLOR_YELLOW);
      Serial.println("      Control is UNSTABLE. GD32 is fighting back.");
      Serial.print(COLOR_RESET);
    }
  } else if (whoami == 0x47) {
    Serial.print(COLOR_GREEN);
    Serial.println("  *** RACE WON! ICM-42688 ACQUIRED! ***");
    Serial.print(COLOR_RESET);
  } else {
    Serial.print(COLOR_RED);
    Serial.println("  Race lost. GD32 got there first.");
    Serial.print(COLOR_RESET);
    Serial.println();
    Serial.println("  The GD32 boots faster than we can grab control.");
    Serial.println("  Hardware bypass (NRST hack) is likely needed.");
  }

  // Reset I2C to normal speed
  Wire.setClock(100000);

  Serial.println();
  printLine('=', 70);
}

// =============================================================
// EXHAUSTIVE BRUTE FORCE
// =============================================================

// Brute force all 2-byte I2C write combinations
void bruteForce2ByteI2C() {
  printBox("BRUTE FORCE: ALL 2-BYTE I2C WRITES", COLOR_RED);
  Serial.println();
  Serial.println("  Testing all 65,536 two-byte write combinations to 0x68");
  Serial.println("  Looking for any combination that unlocks WHO_AM_I");
  Serial.println();
  Serial.println("  This will take approximately 2-4 minutes.");
  Serial.println("  Press any key to stop early.");
  Serial.println();

  unsigned long startTime = millis();
  int tested = 0;
  bool found = false;
  uint8_t foundByte1 = 0, foundByte2 = 0;

  // Test all combinations: first byte = register, second byte = value
  for (int reg = 0; reg < 256 && !found; reg++) {
    for (int val = 0; val < 256 && !found; val++) {
      // Check for user abort
      if (Serial.available()) {
        while (Serial.available()) Serial.read();
        Serial.println();
        Serial.print(COLOR_YELLOW);
        Serial.println("  Stopped by user.");
        Serial.print(COLOR_RESET);
        goto done;
      }

      // Write the 2-byte sequence
      Wire.beginTransmission(0x68);
      Wire.write((uint8_t)reg);
      Wire.write((uint8_t)val);
      Wire.endTransmission();

      delayMicroseconds(100);

      // Check if WHO_AM_I changed
      bool success;
      uint8_t whoami = readRegister(0x68, 0x75, &success);

      if (whoami == 0xE9 || whoami == 0x47) {
        found = true;
        foundByte1 = reg;
        foundByte2 = val;
        Serial.println();
        Serial.print(COLOR_GREEN);
        Serial.println("  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
        Serial.println("  !!!          UNLOCK SEQUENCE FOUND!          !!!");
        Serial.println("  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
        Serial.print(COLOR_RESET);
        Serial.println();
        Serial.print("  Magic sequence: Write 0x");
        if (foundByte1 < 16) Serial.print("0");
        Serial.print(foundByte1, HEX);
        Serial.print(" 0x");
        if (foundByte2 < 16) Serial.print("0");
        Serial.println(foundByte2, HEX);
        Serial.print("  WHO_AM_I now returns: 0x");
        Serial.println(whoami, HEX);
        break;
      }

      // Also check for any non-zero response (partial unlock)
      if (whoami != 0x00 && tested % 1000 == 0) {
        Serial.print(COLOR_YELLOW);
        Serial.print("  Interesting: reg=0x");
        if (reg < 16) Serial.print("0");
        Serial.print(reg, HEX);
        Serial.print(" val=0x");
        if (val < 16) Serial.print("0");
        Serial.print(val, HEX);
        Serial.print(" -> WHO_AM_I=0x");
        Serial.println(whoami, HEX);
        Serial.print(COLOR_RESET);
      }

      tested++;
      yield();

      // Progress update every 4096 tests (~6%)
      if (tested % 4096 == 0) {
        int percent = (tested * 100) / 65536;
        unsigned long elapsed = (millis() - startTime) / 1000;
        Serial.print("  Progress: ");
        Serial.print(tested);
        Serial.print("/65536 (");
        Serial.print(percent);
        Serial.print("%) - ");
        Serial.print(elapsed);
        Serial.println("s elapsed");
      }
    }
  }

done:
  unsigned long totalTime = (millis() - startTime) / 1000;
  Serial.println();
  Serial.print("  Completed ");
  Serial.print(tested);
  Serial.print(" combinations in ");
  Serial.print(totalTime);
  Serial.println(" seconds.");

  if (found) {
    Serial.print(COLOR_GREEN);
    Serial.println("  SUCCESS! Use the magic sequence above to unlock the sensor.");
    Serial.print(COLOR_RESET);
  } else {
    Serial.print(COLOR_RED);
    Serial.println("  No 2-byte unlock sequence found.");
    Serial.print(COLOR_RESET);
  }

  printLine('=', 70);
}

// Brute force 2-byte UART commands
void bruteForce2ByteUART() {
  printBox("BRUTE FORCE: ALL 2-BYTE UART COMMANDS", COLOR_RED);
  Serial.println();
  Serial.println("  Testing all 65,536 two-byte UART commands");
  Serial.println("  Looking for any response or I2C unlock");
  Serial.println();
  Serial.println("  This will take approximately 5-10 minutes per baud rate.");
  Serial.println("  Press any key to stop early.");
  Serial.println();

  uint32_t bauds[] = {9600, 115200};
  int numBauds = 2;

  for (int b = 0; b < numBauds; b++) {
    Serial.print(COLOR_CYAN);
    Serial.print("  === Testing at ");
    Serial.print(bauds[b]);
    Serial.println(" baud ===");
    Serial.print(COLOR_RESET);

    swSerial.end();
    delay(50);
    swSerial.begin(bauds[b], SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
    delay(100);

    unsigned long startTime = millis();
    int tested = 0;
    bool found = false;

    for (int b1 = 0; b1 < 256 && !found; b1++) {
      for (int b2 = 0; b2 < 256 && !found; b2++) {
        // Check for user abort
        if (Serial.available()) {
          while (Serial.available()) Serial.read();
          Serial.println();
          Serial.print(COLOR_YELLOW);
          Serial.println("  Stopped by user.");
          Serial.print(COLOR_RESET);
          swSerial.end();
          printLine('=', 70);
          return;
        }

        // Clear RX buffer
        while (swSerial.available()) swSerial.read();

        // Send 2-byte command
        swSerial.write((uint8_t)b1);
        swSerial.write((uint8_t)b2);

        delay(5);  // Wait for response

        // Check for any response
        if (swSerial.available()) {
          Serial.print(COLOR_GREEN);
          Serial.print("  RESPONSE! Sent: 0x");
          if (b1 < 16) Serial.print("0");
          Serial.print(b1, HEX);
          Serial.print(" 0x");
          if (b2 < 16) Serial.print("0");
          Serial.print(b2, HEX);
          Serial.print(" -> Got: ");
          while (swSerial.available()) {
            uint8_t r = swSerial.read();
            if (r < 16) Serial.print("0");
            Serial.print(r, HEX);
            Serial.print(" ");
          }
          Serial.println();
          Serial.print(COLOR_RESET);
          found = true;
        }

        // Also check I2C after each command
        if (tested % 256 == 0) {
          bool success;
          uint8_t whoami = readRegister(0x68, 0x75, &success);
          if (whoami == 0xE9 || whoami == 0x47) {
            Serial.print(COLOR_GREEN);
            Serial.println("  I2C UNLOCKED after UART command!");
            Serial.print("  Command was: 0x");
            if (b1 < 16) Serial.print("0");
            Serial.print(b1, HEX);
            Serial.print(" 0x");
            if (b2 < 16) Serial.print("0");
            Serial.println(b2, HEX);
            Serial.print(COLOR_RESET);
            found = true;
          }
        }

        tested++;
        yield();

        // Progress every 8192 tests
        if (tested % 8192 == 0) {
          int percent = (tested * 100) / 65536;
          Serial.print("  Progress: ");
          Serial.print(percent);
          Serial.println("%");
        }
      }
    }

    if (!found) {
      Serial.println("  No response at this baud rate.");
    }
    Serial.println();
  }

  swSerial.end();
  printLine('=', 70);
}

// Brute force with WitMotion-style framing (0xFF 0xAA prefix)
void bruteForceWitMotion() {
  printBox("BRUTE FORCE: WITMOTION-STYLE COMMANDS", COLOR_RED);
  Serial.println();
  Serial.println("  Testing 0xFF 0xAA [REG] [VAL_L] [VAL_H] format");
  Serial.println("  256 x 256 x 256 = 16.7 million combinations");
  Serial.println();
  Serial.println("  Optimized: Testing common register ranges first.");
  Serial.println("  Press any key to stop.");
  Serial.println();

  swSerial.end();
  delay(50);
  swSerial.begin(9600, SWSERIAL_8N1, RX_PIN, TX_PIN, false, 256);
  delay(100);

  // Focus on likely registers (0x00-0x7F) with common values
  uint8_t commonVals[] = {0x00, 0x01, 0x02, 0x0F, 0x10, 0x1F, 0x80, 0xFF};
  int numVals = 8;

  int tested = 0;
  bool found = false;

  Serial.println("  Phase 1: Common values with all registers...");

  for (int reg = 0; reg < 256 && !found; reg++) {
    for (int vi = 0; vi < numVals && !found; vi++) {
      for (int vj = 0; vj < numVals && !found; vj++) {
        if (Serial.available()) {
          while (Serial.available()) Serial.read();
          Serial.print(COLOR_YELLOW);
          Serial.println("  Stopped by user.");
          Serial.print(COLOR_RESET);
          goto done2;
        }

        // Clear buffer
        while (swSerial.available()) swSerial.read();

        // Send WitMotion-style command
        swSerial.write(0xFF);
        swSerial.write(0xAA);
        swSerial.write((uint8_t)reg);
        swSerial.write(commonVals[vi]);
        swSerial.write(commonVals[vj]);

        delay(10);

        // Check for response
        if (swSerial.available()) {
          Serial.print(COLOR_GREEN);
          Serial.print("  RESPONSE! Cmd: FF AA ");
          if (reg < 16) Serial.print("0");
          Serial.print(reg, HEX);
          Serial.print(" ");
          if (commonVals[vi] < 16) Serial.print("0");
          Serial.print(commonVals[vi], HEX);
          Serial.print(" ");
          if (commonVals[vj] < 16) Serial.print("0");
          Serial.print(commonVals[vj], HEX);
          Serial.print(" -> ");
          while (swSerial.available()) {
            uint8_t r = swSerial.read();
            if (r < 16) Serial.print("0");
            Serial.print(r, HEX);
            Serial.print(" ");
          }
          Serial.println();
          Serial.print(COLOR_RESET);
          found = true;
        }

        // Check I2C
        bool success;
        uint8_t whoami = readRegister(0x68, 0x75, &success);
        if (whoami == 0xE9 || whoami == 0x47) {
          Serial.print(COLOR_GREEN);
          Serial.println("  I2C UNLOCKED!");
          Serial.print(COLOR_RESET);
          found = true;
        }

        tested++;
        yield();
      }
    }

    if (reg % 32 == 31) {
      Serial.print("  Tested registers 0x00-0x");
      Serial.println(reg, HEX);
    }
  }

done2:
  Serial.println();
  Serial.print("  Tested ");
  Serial.print(tested);
  Serial.println(" WitMotion-style combinations.");

  if (!found) {
    Serial.print(COLOR_RED);
    Serial.println("  No working WitMotion command found.");
    Serial.print(COLOR_RESET);
  }

  swSerial.end();
  printLine('=', 70);
}

// Master brute force menu
void exhaustiveBruteForce() {
  printBox("EXHAUSTIVE BRUTE FORCE MENU", COLOR_RED);
  Serial.println();
  Serial.println("  Select brute force method:");
  Serial.println();
  Serial.println("    [a] - 2-byte I2C writes (65K combos, ~3 min)");
  Serial.println("    [b] - 2-byte UART commands (65K combos, ~10 min)");
  Serial.println("    [c] - WitMotion-style 5-byte (optimized, ~5 min)");
  Serial.println("    [x] - Cancel");
  Serial.println();
  Serial.print("  Choice: ");

  while (!Serial.available()) {
    delay(100);
    yield();
  }

  char choice = Serial.read();
  while (Serial.available()) Serial.read();
  Serial.println(choice);
  Serial.println();

  switch (choice) {
    case 'a':
    case 'A':
      bruteForce2ByteI2C();
      break;
    case 'b':
    case 'B':
      bruteForce2ByteUART();
      break;
    case 'c':
    case 'C':
      bruteForceWitMotion();
      break;
    default:
      Serial.println("  Cancelled.");
      break;
  }
}

// Combined Gemini bypass attempt
void geminiBypass() {
  printBox("GEMINI SOFTWARE BYPASS - FULL SEQUENCE", COLOR_GREEN);
  Serial.println();
  Serial.println("  Running both software bypass methods from Gemini's analysis...");
  Serial.println();

  // Method 1: WitMotion unlock
  Serial.println("  ========== METHOD 1: WitMotion Unlock ==========");
  witMotionUnlock();

  // Check if it worked
  bool success;
  uint8_t whoami = readRegister(0x68, 0x75, &success);
  if (whoami == 0xE9 || whoami == 0x47) {
    Serial.println();
    Serial.print(COLOR_GREEN);
    Serial.println("  METHOD 1 SUCCEEDED! No need for Method 2.");
    Serial.print(COLOR_RESET);
    return;
  }

  Serial.println();
  Serial.println("  ========== METHOD 2: I2C Race Condition ==========");
  i2cRaceCondition();

  // Final check
  whoami = readRegister(0x68, 0x75, &success);
  Serial.println();
  Serial.print("  FINAL STATUS: WHO_AM_I = 0x");
  if (whoami < 16) Serial.print("0");
  Serial.print(whoami, HEX);

  if (whoami == 0xE9 || whoami == 0x47) {
    Serial.print(COLOR_GREEN);
    Serial.println(" - SENSOR UNLOCKED!");
    Serial.print(COLOR_RESET);
  } else {
    Serial.print(COLOR_RED);
    Serial.println(" - Still locked. Hardware bypass may be needed.");
    Serial.print(COLOR_RESET);
  }

  printLine('=', 70);
}

// Full brute force scan
void fullBruteForce() {
  printBox("FULL BRUTE FORCE PROTOCOL DISCOVERY", COLOR_RED);
  Serial.println();
  Serial.print(COLOR_YELLOW);
  Serial.println("  This will take several minutes. Press any key to skip a test.");
  Serial.print(COLOR_RESET);
  Serial.println();

  Serial.println("  [1/4] I2C Register Dump...");
  bruteForceI2CRegisters();
  if (Serial.available()) { while(Serial.available()) Serial.read(); return; }

  Serial.println("  [2/4] I2C Magic Sequences...");
  bruteForceI2CUnlock();
  if (Serial.available()) { while(Serial.available()) Serial.read(); return; }

  Serial.println("  [3/4] Spontaneous UART Monitor...");
  monitorSpontaneousUART();
  if (Serial.available()) { while(Serial.available()) Serial.read(); return; }

  Serial.println("  [4/4] UART Command Scan...");
  bruteForceUARTCommands();

  printBox("BRUTE FORCE COMPLETE", COLOR_GREEN);
  Serial.println();
  Serial.println("  Check above for any non-zero data or responses.");
  Serial.println("  If everything is zero/no response, the module likely");
  Serial.println("  requires proprietary software or hardware bypass.");
  Serial.println();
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
  Serial.println("        GY-601N1 DIAGNOSTIC TOOL - BRUTE FORCE EDITION");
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
  Serial.println("  BASIC TESTS:");
  Serial.print(COLOR_RESET);
  Serial.println("    [i] - I2C diagnostic (read only)");
  Serial.println("    [w] - I2C write test (wake up attempts)");
  Serial.println("    [t] - UART WitMotion commands");
  Serial.println("    [u] - UART passive monitor");
  Serial.println();
  Serial.print(COLOR_MAGENTA);
  Serial.println("  BRUTE FORCE ATTACKS:");
  Serial.print(COLOR_RESET);
  Serial.println("    [1] - Dump ALL 256 I2C registers");
  Serial.println("    [2] - Try magic I2C unlock sequences");
  Serial.println("    [3] - Monitor spontaneous UART output");
  Serial.println("    [4] - Scan all UART commands (0x00-0xFF)");
  Serial.print(COLOR_CYAN);
  Serial.println("    [5] - DEEP ANALYSIS of discovered registers");
  Serial.println("    [6] - RAPID SAMPLING (catch dynamic data)");
  Serial.print(COLOR_YELLOW);
  Serial.println("    [7] - STABILITY TEST (slow I2C, filter noise)");
  Serial.print(COLOR_RESET);
  Serial.println();
  Serial.print(COLOR_GREEN);
  Serial.println("  GEMINI SOFTWARE BYPASS (NO SOLDERING!):");
  Serial.print(COLOR_RESET);
  Serial.println("    [8] - WitMotion UNLOCK sequence");
  Serial.println("    [9] - I2C RACE CONDITION attack");
  Serial.print(COLOR_GREEN);
  Serial.println("    [g] - FULL GEMINI BYPASS (try both methods)");
  Serial.print(COLOR_RESET);
  Serial.println();
  Serial.print(COLOR_RED);
  Serial.println("  EXHAUSTIVE BRUTE FORCE:");
  Serial.println("    [x] - EXHAUSTIVE brute force menu (65K+ combinations)");
  Serial.print(COLOR_RESET);
  Serial.println();
  Serial.println("    [f] - Quick brute force (register dump + magic sequences)");
  Serial.print(COLOR_RESET);
  Serial.println();
  Serial.println("    [b] - Change baud | [s] - Stop | [c] - Clear | [h] - Help");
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

      case 'w':
      case 'W':
        if (uartMonitoring) stopUART();
        testI2CWrite();
        break;

      case 't':
      case 'T':
        if (uartMonitoring) stopUART();
        testWitMotionUART();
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

      // Brute force commands
      case '1':
        if (uartMonitoring) stopUART();
        bruteForceI2CRegisters();
        break;

      case '2':
        if (uartMonitoring) stopUART();
        bruteForceI2CUnlock();
        break;

      case '3':
        if (uartMonitoring) stopUART();
        monitorSpontaneousUART();
        break;

      case '4':
        if (uartMonitoring) stopUART();
        bruteForceUARTCommands();
        break;

      case '5':
        if (uartMonitoring) stopUART();
        analyzeDiscoveredRegisters();
        break;

      case '6':
        if (uartMonitoring) stopUART();
        rapidSampling();
        break;

      case '7':
        if (uartMonitoring) stopUART();
        stabilityTest();
        break;

      case '8':
        if (uartMonitoring) stopUART();
        witMotionUnlock();
        break;

      case '9':
        if (uartMonitoring) stopUART();
        i2cRaceCondition();
        break;

      case 'g':
      case 'G':
        if (uartMonitoring) stopUART();
        geminiBypass();
        break;

      case 'f':
      case 'F':
        if (uartMonitoring) stopUART();
        fullBruteForce();
        break;

      case 'x':
      case 'X':
        if (uartMonitoring) stopUART();
        exhaustiveBruteForce();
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
