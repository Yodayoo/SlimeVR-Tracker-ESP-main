/*
 * I2C Diagnostic Tool - Serial Output
 * For isolating GY-601N1 / ICM-45686 communication issues
 *
 * Connect via USB (COM6) and open serial monitor at 115200 baud
 * Press ENTER or send any character to re-run tests
 */

#include <Arduino.h>
#include <Wire.h>

// I2C pins (match your SlimeVR config)
#define SDA_PIN D2  // GPIO4
#define SCL_PIN D1  // GPIO5

// Test results storage
struct RegisterResult {
  uint8_t addr;
  uint8_t value;
  const char* name;
  uint8_t expected;
  bool success;
};

struct DeviceResult {
  uint8_t address;
  const char* name;
  bool detected;
  RegisterResult regs[10];
  int regCount;
  bool hasNonZero;
};

DeviceResult devices[8];
int deviceCount = 0;

// Read a single register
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

// Print a horizontal line
void printLine(char c = '-', int len = 60) {
  for (int i = 0; i < len; i++) Serial.print(c);
  Serial.println();
}

// Print hex value with 0x prefix
void printHex(uint8_t val) {
  Serial.print("0x");
  if (val < 16) Serial.print("0");
  Serial.print(val, HEX);
}

// Scan I2C bus
void scanI2C() {
  deviceCount = 0;

  Serial.println("\n[SCAN] Scanning I2C bus...");

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t error = Wire.endTransmission();

    if (error == 0 && deviceCount < 8) {
      devices[deviceCount].address = addr;
      devices[deviceCount].detected = true;
      devices[deviceCount].regCount = 0;
      devices[deviceCount].hasNonZero = false;

      // Name known devices
      if (addr == 0x68) {
        devices[deviceCount].name = "IMU (ICM-45686/42688/BMI323)";
      } else if (addr == 0x7E) {
        devices[deviceCount].name = "Magnetometer";
      } else if (addr == 0x0D) {
        devices[deviceCount].name = "QMC Magnetometer";
      } else {
        devices[deviceCount].name = "Unknown Device";
      }

      deviceCount++;
    }
  }
}

// Test IMU registers
void testIMU(DeviceResult* dev) {
  struct { uint8_t addr; const char* name; uint8_t expected; } regs[] = {
    {0x72, "WHO_AM_I (ICM45686)", 0xE9},
    {0x75, "WHO_AM_I (ICM42688)", 0x47},
    {0x00, "WHO_AM_I (BMI323)", 0x43},
    {0x4E, "PWR_MGMT0", 0x00},
    {0x7F, "REG_BANK_SEL", 0x00},
    {0x01, "DEVICE_CONFIG", 0x00},
    {0x11, "INT_CONFIG", 0x00},
  };

  int count = sizeof(regs) / sizeof(regs[0]);
  for (int i = 0; i < count && dev->regCount < 10; i++) {
    bool success;
    uint8_t val = readRegister(dev->address, regs[i].addr, &success);

    dev->regs[dev->regCount].addr = regs[i].addr;
    dev->regs[dev->regCount].value = val;
    dev->regs[dev->regCount].name = regs[i].name;
    dev->regs[dev->regCount].expected = regs[i].expected;
    dev->regs[dev->regCount].success = success;
    dev->regCount++;

    if (val != 0x00) dev->hasNonZero = true;
  }
}

// Test Magnetometer registers
void testMAG(DeviceResult* dev) {
  struct { uint8_t addr; const char* name; uint8_t expected; } regs[] = {
    {0x0D, "CHIP_ID", 0xFF},
    {0x00, "DATA_X_LSB", 0x00},
    {0x01, "DATA_X_MSB", 0x00},
    {0x06, "STATUS", 0x00},
    {0x09, "CONTROL1", 0x00},
  };

  int count = sizeof(regs) / sizeof(regs[0]);
  for (int i = 0; i < count && dev->regCount < 10; i++) {
    bool success;
    uint8_t val = readRegister(dev->address, regs[i].addr, &success);

    dev->regs[dev->regCount].addr = regs[i].addr;
    dev->regs[dev->regCount].value = val;
    dev->regs[dev->regCount].name = regs[i].name;
    dev->regs[dev->regCount].expected = regs[i].expected;
    dev->regs[dev->regCount].success = success;
    dev->regCount++;

    if (val != 0x00) dev->hasNonZero = true;
  }
}

// Test generic device
void testGeneric(DeviceResult* dev) {
  for (int i = 0; i < 5 && dev->regCount < 10; i++) {
    bool success;
    uint8_t val = readRegister(dev->address, i, &success);

    dev->regs[dev->regCount].addr = i;
    dev->regs[dev->regCount].value = val;
    dev->regs[dev->regCount].name = "Register";
    dev->regs[dev->regCount].expected = 0x00;
    dev->regs[dev->regCount].success = success;
    dev->regCount++;

    if (val != 0x00) dev->hasNonZero = true;
  }
}

// Run all tests
void runAllTests() {
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  delay(100);

  // Header
  Serial.println("\n");
  printLine('=', 60);
  Serial.println("       I2C DIAGNOSTIC TOOL - GY-601N1 / ICM-45686");
  printLine('=', 60);
  Serial.print("  SDA: D2 (GPIO4)   SCL: D1 (GPIO5)   Speed: 100kHz\n");
  printLine('=', 60);

  // Scan
  scanI2C();

  // Test each device
  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].address == 0x68) {
      testIMU(&devices[i]);
    } else if (devices[i].address == 0x7E || devices[i].address == 0x0D) {
      testMAG(&devices[i]);
    } else {
      testGeneric(&devices[i]);
    }
  }

  // Print scan results
  Serial.println("\n[1] I2C BUS SCAN");
  printLine('-', 60);

  if (deviceCount == 0) {
    Serial.println("  [FAIL] No devices found!");
    Serial.println("  Check: VCC->3.3V, GND->GND, SDA->D2, SCL->D1");
  } else {
    Serial.print("  Found ");
    Serial.print(deviceCount);
    Serial.println(" device(s):");
    for (int i = 0; i < deviceCount; i++) {
      Serial.print("    [OK] ");
      printHex(devices[i].address);
      Serial.print(" - ");
      Serial.println(devices[i].name);
    }
  }

  // Print register results for each device
  for (int i = 0; i < deviceCount; i++) {
    Serial.println();
    Serial.print("[");
    Serial.print(i + 2);
    Serial.print("] DEVICE ");
    printHex(devices[i].address);
    Serial.print(" - ");
    Serial.println(devices[i].name);
    printLine('-', 60);

    // Status
    if (devices[i].hasNonZero) {
      Serial.println("  [PASS] Chip is responding with data!");
    } else {
      Serial.println("  [FAIL] All registers return 0x00 - No communication!");
    }
    Serial.println();

    // Register table header
    Serial.println("  Register               Addr    Value   Expected  Status");
    Serial.println("  --------------------   ----    -----   --------  ------");

    for (int j = 0; j < devices[i].regCount; j++) {
      RegisterResult* r = &devices[i].regs[j];

      // Name (padded to 20 chars)
      Serial.print("  ");
      int nameLen = strlen(r->name);
      Serial.print(r->name);
      for (int k = nameLen; k < 22; k++) Serial.print(" ");

      // Address
      printHex(r->addr);
      Serial.print("    ");

      // Value
      printHex(r->value);
      Serial.print("    ");

      // Expected
      if (r->expected != 0x00) {
        printHex(r->expected);
      } else {
        Serial.print("  - ");
      }
      Serial.print("      ");

      // Status
      if (r->value != 0x00) {
        if (r->expected != 0x00 && r->value == r->expected) {
          Serial.println("[MATCH!]");
        } else {
          Serial.println("[DATA]");
        }
      } else {
        if (r->expected != 0x00) {
          Serial.println("[ZERO]");
        } else {
          Serial.println("-");
        }
      }
    }
  }

  // Diagnosis
  Serial.println();
  printLine('=', 60);
  Serial.println("                      DIAGNOSIS");
  printLine('=', 60);

  bool imuFound = false, imuWorks = false;
  bool magFound = false, magWorks = false;

  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].address == 0x68) {
      imuFound = true;
      imuWorks = devices[i].hasNonZero;
    }
    if (devices[i].address == 0x7E || devices[i].address == 0x0D) {
      magFound = true;
      magWorks = devices[i].hasNonZero;
    }
  }

  Serial.println();
  Serial.println("  Test Results:");
  Serial.print("    IMU (0x68):  ");
  if (!imuFound) Serial.println("NOT FOUND");
  else if (imuWorks) Serial.println("WORKING");
  else Serial.println("FOUND but NO DATA");

  Serial.print("    MAG (0x7E):  ");
  if (!magFound) Serial.println("NOT FOUND");
  else if (magWorks) Serial.println("WORKING");
  else Serial.println("FOUND but NO DATA");

  Serial.println();
  Serial.println("  Verdict:");

  if (!imuFound && !magFound) {
    Serial.println("    [FAIL] No devices on I2C bus");
    Serial.println("    -> Check wiring connections");
  }
  else if (imuWorks) {
    Serial.println("    [PASS] IMU is communicating!");
    Serial.println("    -> Issue is in SlimeVR firmware config, not hardware");
  }
  else if (imuFound && !imuWorks && magFound && magWorks) {
    Serial.println("    [INFO] MAG works but IMU doesn't");
    Serial.println("    -> I2C bus is OK");
    Serial.println("    -> Problem is specific to IMU chip");
    Serial.println("    -> Check: PS pin bridged to VCC for I2C mode?");
  }
  else if (imuFound && !imuWorks && magFound && !magWorks) {
    Serial.println("    [FAIL] Both chips found but neither returns data");
    Serial.println("    -> Module-level I2C problem");
    Serial.println("    -> Possible: Onboard MCU interfering");
    Serial.println("    -> Possible: Need hardware modification");
  }
  else if (imuFound && !imuWorks) {
    Serial.println("    [FAIL] IMU found but returns all zeros");
    Serial.println("    -> Cannot determine if I2C bus or chip issue");
    Serial.println("    -> Try: Connect a known-good I2C device to test bus");
    Serial.println("    -> Check: PS pin bridged to VCC?");
  }

  Serial.println();
  printLine('=', 60);
  Serial.println("  Press ENTER to run tests again...");
  printLine('=', 60);
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // Wait for serial monitor to connect

  runAllTests();
}

void loop() {
  // Re-run tests when any key is pressed
  if (Serial.available()) {
    while (Serial.available()) Serial.read();  // Clear buffer
    runAllTests();
  }
  delay(100);
}
