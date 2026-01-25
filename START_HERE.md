# 👋 START HERE - GY-601N1 Investigation

## Quick Status

✅ **Root cause identified:** GY-601N1 has onboard GD32E23x MCU that blocks I2C access
✅ **Diagnostic tools ready:** 3 different tools to test your module
⏳ **Next action:** Test if your module works via UART or needs replacement

## What's the Problem?

Your GY-601N1 module has an **onboard microcontroller (GD32E23x)** that sits between the external I2C pins and the actual IMU sensor. This MCU intercepts all I2C communication and doesn't pass it through to the sensors.

**Evidence:**
- I2C scan finds devices at 0x68 (IMU) and 0x7E (magnetometer)
- But all register reads return 0x00 (zeros)
- This confirms the GD32 MCU is responding but not forwarding requests

## What You Need to Do

### Step 1: Test Your Module (Choose One Tool)

Pick the diagnostic tool that works best for you:

#### 🏆 Option A: USB Diagnostic (EASIEST!)

No WiFi setup needed, just use USB cable:

```bash
cd usb_diagnostic
pio run -t upload --upload-port COM3
pio device monitor --port COM3 --baud 115200
```

Then press `i` for I2C test, `u` for UART test. Done!

👉 **See: `usb_diagnostic/README.md`**

---

#### 🎨 Option B: Web Interface (PRETTIEST!)

Visual interface in your browser (needs WiFi):

```bash
cd web_diagnostic
pio run -t upload --upload-port COM3
pio run -t uploadfs --upload-port COM3
```

Connect to `GY601-Diagnostic` WiFi → Open http://192.168.4.1

👉 **See: `WEB_DIAGNOSTIC_GUIDE.md`**

---

#### 💻 Option C: Command Line Tools

For advanced users who like terminals:

- `i2c_diagnostic/` - I2C scan
- `uart_test/` - UART monitoring

👉 **See respective README.md files**

---

### Step 2: Based on Results, Choose Your Path

The diagnostic tool will tell you which scenario applies:

#### ✅ Scenario 1: I2C Works
```
Good news! Your module is fine.
→ Configure SlimeVR firmware and use it normally.
```

#### ⚠️ Scenario 2: UART Works
```
Module outputs data via UART instead of I2C.
→ Write custom UART driver for SlimeVR.
→ Note: Precomputed angles are less accurate than raw data.
```

#### ❌ Scenario 3: Both Fail (Most Likely)
```
Module doesn't work with I2C or UART.
→ Replace with bare ICM-45686 breakout board (~$15).
→ Avoid "GY-" modules, get direct I2C/SPI access boards.
```

## File Guide

### 📖 Documentation (Read These)

| File | Purpose |
|------|---------|
| **START_HERE.md** | This file - overview and next steps |
| **QUICK_START.md** | Fast setup instructions for your specific device |
| **NEXT_STEPS.md** | Detailed decision tree and action plan |
| **INVESTIGATION_STATUS.md** | Technical background and full findings |
| **WEB_DIAGNOSTIC_GUIDE.md** | Visual guide for web interface |

### 🔧 Diagnostic Tools (Use One)

| Folder | Description | Best For |
|--------|-------------|----------|
| **usb_diagnostic/** | USB + Serial monitor | 🏆 Most people - simple & fast |
| **web_diagnostic/** | WiFi + Browser interface | Visual learners, mobile users |
| **i2c_diagnostic/** | Basic I2C scanner | Advanced users |
| **uart_test/** | Basic UART monitor | Advanced users |

### 📁 Other Folders

| Folder | Purpose |
|--------|---------|
| **src/** | Main SlimeVR firmware (won't work yet) |
| **lib/** | SlimeVR libraries |
| **boards/** | Board configurations |

## Hardware Setup

```
GY-601N1 Module          ESP8266 D1 Mini
===============          ===============
VCC              --->    3.3V  (⚠️ NOT 5V!)
GND              --->    GND
SDA              --->    D2 (GPIO4)
SCL              --->    D1 (GPIO5)
TX               --->    D0 (GPIO16) - for UART test
RX               --->    D4 (GPIO2)  - for UART test (optional)
```

## Decision Tree

```
Start
  │
  ├─ Upload diagnostic tool (usb_diagnostic recommended)
  │
  ├─ Run I2C test
  │  │
  │  ├─ ✅ Works? → Configure SlimeVR firmware!
  │  │
  │  └─ ❌ Fails? → Run UART test
  │     │
  │     ├─ ✅ Works? → Write UART driver
  │     │
  │     └─ ❌ Fails? → Replace module
  │
  └─ Done!
```

## Common Questions

**Q: Which tool should I use?**
A: Start with `usb_diagnostic/` - it's the simplest!

**Q: Do I need to know how to code?**
A: No! Just upload and press keys. The tool does everything.

**Q: My serial port is not COM3**
A: Replace `COM3` with your port number in all commands. Check with `pio device list`

**Q: Can I use Arduino IDE instead of PlatformIO?**
A: Yes, but PlatformIO is recommended. These tools are designed for PlatformIO.

**Q: Will this damage my module?**
A: No! These are read-only diagnostic tests. Completely safe.

**Q: How long does this take?**
A: Upload: ~30 seconds. Tests: ~10 seconds each.

## What the Tools Test

### I2C Test
- Scans for devices on I2C bus
- Reads WHO_AM_I and control registers
- Checks if data is non-zero
- Provides diagnosis

### UART Test
- Listens on multiple baud rates (9600, 115200, etc.)
- Auto-detects WitMotion protocol packets
- Shows raw hex data and parsed angles
- Tells you if module outputs serial data

## After Testing

The diagnostic tool will give you specific recommendations:

**✅ If hardware works:**
```bash
cd ../src
# Configure and upload main SlimeVR firmware
```

**⚠️ If UART works:**
- Consider writing custom driver
- Or replace module for better accuracy

**❌ If neither works:**
- Order bare ICM-45686 breakout (~$15)
- Search: "ICM-45686 breakout board"
- Avoid modules with onboard MCU

## Need Help?

1. Read the diagnostic output - it tells you exactly what's wrong
2. Check `NEXT_STEPS.md` for detailed solutions
3. Review `INVESTIGATION_STATUS.md` for technical background

## Ready to Start?

### Absolute Fastest Path:

```bash
# 1. Navigate to USB diagnostic tool
cd D:\Project\Jonathan\SlimeVR-Tracker-ESP-main\usb_diagnostic

# 2. Upload
pio run -t upload --upload-port COM3

# 3. Monitor
pio device monitor --port COM3 --baud 115200

# 4. Press 'i' to test I2C, then 'u' to test UART

# 5. Read the diagnosis and follow recommendations!
```

That's it! The tool will guide you from there. 🎉

---

**Good luck! The diagnostic tools will tell you exactly what to do next.**
