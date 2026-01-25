# GY-601N1 / ICM-45686 Investigation Status

## Last Updated: 2026-01-25

## Current Status: ROOT CAUSE IDENTIFIED

The GY-601N1 module has an **onboard MCU (GD32E23x)** that blocks direct I2C communication with the sensors.

---

## Diagnostic Results

| Test | Result |
|------|--------|
| I2C Bus Scan | Both devices found (0x68 IMU, 0x7E MAG) |
| IMU Register Reads | All return 0x00 |
| Magnetometer Register Reads | All return 0x00 |

**Verdict:** Module-level I2C problem - both chips ACK but return no data.

---

## Root Cause Analysis

### Hardware Architecture (GY-601N1)
The module contains:
- **ICM-42688 or ICM-45686** accelerometer/gyroscope
- **GD32E23x microcontroller** (GigaDevice ARM-based MCU)
- LDO regulator and level shifter
- Magnetometer

### The Problem
The onboard GD32 MCU sits between the external I2C pins and the actual sensors:
```
ESP32 <--I2C--> GD32 MCU <--internal I2C--> ICM-45686 + Magnetometer
```

The GD32 responds to I2C addresses 0x68 and 0x7E, but it doesn't pass through register reads to the actual sensors. This is why:
- Devices are "found" on the I2C bus (GD32 ACKs the addresses)
- All register reads return 0x00 (GD32 doesn't relay the requests)

### Evidence
- EEVBlog forum confirms: "no communication between the MCU and the Accelerometer"
- Some variants output "precomputed angles on the UART R/T pins"
- Module firmware behavior is undocumented

---

## Options Going Forward

### Option 1: Use UART Protocol (if module supports it)
Some GY-601N1 variants use WitMotion-compatible protocol on UART pins:
- Baud rate: typically 9600 or 115200
- Protocol: WitMotion standard (binary, not ASCII)
- Data format: Precomputed angles, not raw sensor data

**To test:** Connect TX/RX pins to ESP32 UART and listen for data.

### Option 2: Hardware Bypass
Solder directly to the ICM-45686 chip's I2C pads, bypassing the GD32 MCU.
- Requires fine soldering skills
- Risk of damaging the module
- Would give direct sensor access

### Option 3: Replace the Module
Use a bare ICM-45686 breakout board without an intermediary MCU:
- [Amazon: ICM-45686 Breakout](https://www.amazon.com/ICM-45686-Accelerometer-Gyroscope-Breakout-Compatible/dp/B0FP2VBG39)
- Direct I2C/SPI access to sensor
- Compatible with existing SlimeVR drivers

### Option 4: Reverse Engineer UART Protocol
If the module outputs data on UART:
1. Connect logic analyzer to TX pin
2. Capture data stream
3. Decode protocol (likely WitMotion-compatible)
4. Write custom parser

---

## WitMotion Protocol Reference (if applicable)

If the GY-601N1 uses WitMotion protocol:
- Data is binary (hex), not ASCII
- Each packet: low byte first, then high byte
- Conversion: `DATA = (short)((short)DATA_H << 8 | DATA_L)`
- Angle registers: 0x3D, 0x3E, 0x3F (6 bytes total)

Documentation: https://wit-motion.gitbook.io/witmotion-sdk/wit-standard-protocol/wit-standard-communication-protocol

---

## Files in This Project

- `i2c_diagnostic/` - I2C diagnostic tool (confirms the problem)
- `src/` - Main SlimeVR firmware (won't work until hardware issue resolved)

---

## To Continue Investigation

### Test UART Output
```cpp
// Connect GY-601N1 TX to ESP32 RX (GPIO16)
Serial2.begin(115200, SERIAL_8N1, 16, 17);
while (true) {
  if (Serial2.available()) {
    Serial.printf("%02X ", Serial2.read());
  }
}
```

### Resources
- [EEVBlog Forum Thread](https://www.eevblog.com/forum/projects/gy-601n1-accelerometer-module-how-can-i-communicate-with-it/)
- [ICM-45686 Datasheet](https://invensense.tdk.com/download-pdf/icm-45686-datasheet/)
- [TDK Arduino Library](https://github.com/tdk-invn-oss/motion.arduino.ICM45686)
- [WitMotion Protocol](https://wit-motion.gitbook.io/witmotion-sdk/)

---

## Session Summary for Next Computer

```
Continue SlimeVR tracker investigation

Project: D:\Projects\SlimeVR-Tracker-ESP-main\SlimeVR-Tracker-ESP-main

ROOT CAUSE FOUND: GY-601N1 has onboard GD32E23x MCU that blocks direct I2C.

Diagnostic confirmed:
- Both IMU (0x68) and MAG (0x7E) detected on I2C bus
- Both return 0x00 for all register reads
- This is because GD32 MCU intercepts I2C, doesn't pass through

Next steps to try:
1. Test UART pins - module may output precomputed angles via serial
2. Or replace module with bare ICM-45686 breakout board
3. Or hardware bypass (solder directly to sensor)

Diagnostic tool location: i2c_diagnostic/src/main.cpp
Run with: pio device monitor --port COM6 --baud 115200
```
