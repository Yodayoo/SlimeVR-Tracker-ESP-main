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

- `usb_diagnostic/` - **USB diagnostic tool (🏆 RECOMMENDED - simplest, no WiFi!)**
- `web_diagnostic/` - Web-based diagnostic tool (visual interface, needs WiFi)
- `i2c_diagnostic/` - I2C diagnostic tool (basic command-line version)
- `uart_test/` - UART test tool (basic command-line version)
- `src/` - Main SlimeVR firmware (won't work until hardware issue resolved)

---

## To Continue Investigation

### USB Diagnostic Tool (🏆 RECOMMENDED - Simplest!)

**The fastest and easiest way:**

```bash
cd usb_diagnostic
pio run -t upload --upload-port COM3
pio device monitor --port COM3 --baud 115200
```

**Then use the interactive menu:**
- Press `i` for I2C diagnostic
- Press `u` for UART monitor
- Color-coded results with automatic diagnosis!

**Why this is best:**
- ✅ No WiFi setup needed
- ✅ Instant feedback
- ✅ Color-coded results
- ✅ Interactive menu
- ✅ Works with USB cable you're already using!

See `usb_diagnostic/README.md` for full guide.

---

### Alternative: Web Interface

For a graphical interface (requires WiFi setup):

```bash
cd web_diagnostic
pio run -t upload --upload-port COM3
pio run -t uploadfs --upload-port COM3
```

Connect to `GY601-Diagnostic` WiFi and open http://192.168.4.1

See `web_diagnostic/README.md` for details.

---

### Alternative: Command-Line Tools

Basic serial output tools:
- `i2c_diagnostic/` - I2C testing
- `uart_test/` - UART testing

See respective README files for usage.

### Resources
- [EEVBlog Forum Thread](https://www.eevblog.com/forum/projects/gy-601n1-accelerometer-module-how-can-i-communicate-with-it/)
- [ICM-45686 Datasheet](https://invensense.tdk.com/download-pdf/icm-45686-datasheet/)
- [TDK Arduino Library](https://github.com/tdk-invn-oss/motion.arduino.ICM45686)
- [WitMotion Protocol](https://wit-motion.gitbook.io/witmotion-sdk/)

---

## Session Summary for Next Computer

```
Continue SlimeVR tracker investigation

Project: D:\Project\Jonathan\SlimeVR-Tracker-ESP-main

ROOT CAUSE FOUND: GY-601N1 has onboard GD32E23x MCU that blocks direct I2C.

Diagnostic confirmed:
- Both IMU (0x68) and MAG (0x7E) detected on I2C bus
- Both return 0x00 for all register reads
- This is because GD32 MCU intercepts I2C, doesn't pass through

UART test tool created and ready to use:
- Location: uart_test/
- Automatically detects WitMotion protocol
- Tests multiple baud rates
- See uart_test/README.md for instructions

Next immediate action:
1. Connect GY-601N1 TX to ESP D0 (GPIO16)
2. cd uart_test && pio run -t upload && pio device monitor
3. Check if module outputs UART data

Alternative paths if UART fails:
- Replace with bare ICM-45686 breakout board
- Hardware bypass (solder to sensor I2C pads)
```
