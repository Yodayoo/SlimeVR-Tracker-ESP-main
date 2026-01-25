# 🚀 Quick Start Guide

## Your Device Info

- **Serial Port:** COM3
- **Board:** ESP8266 D1 Mini

## Choose Your Tool

### Option A: USB Diagnostic (RECOMMENDED! 🏆)

**Simplest and fastest** - No WiFi setup needed!

```bash
cd D:\Project\Jonathan\SlimeVR-Tracker-ESP-main\usb_diagnostic

# Upload firmware
pio run -t upload --upload-port COM3

# Open serial monitor
pio device monitor --port COM3 --baud 115200
```

Then press **`i`** for I2C test or **`u`** for UART test!

See: `usb_diagnostic/README.md` for full guide.

---

### Option B: Web Interface

Beautiful visual interface, but requires WiFi setup.

```bash
cd D:\Project\Jonathan\SlimeVR-Tracker-ESP-main\web_diagnostic

# Upload firmware
pio run -t upload --upload-port COM3

# Upload web interface files
pio run -t uploadfs --upload-port COM3
```

**Wait for:** "SUCCESS" messages (takes ~1 minute total)

Then connect to WiFi and open browser (see below).

### 2. Connect Hardware

Connect your GY-601N1 module to the ESP8266:

```
GY-601N1          ESP8266 D1 Mini
--------          ---------------
VCC        --->   3.3V
GND        --->   GND
SDA        --->   D2
SCL        --->   D1
TX         --->   D0  (for UART test)
RX         --->   D4  (for UART test, optional)
```

**Important:** Use 3.3V, NOT 5V!

### 3. Power On and Connect

1. **Unplug USB** from computer (ESP will restart)
2. **Wait 10 seconds** for ESP to boot
3. **Connect to WiFi:**
   - Open WiFi settings on your phone/computer
   - Look for network: **`GY601-Diagnostic`**
   - Password: **`diagnose123`**

### 4. Open Web Interface

1. Open your web browser (Chrome, Firefox, Safari, etc.)
2. Go to: **http://192.168.4.1**
3. You should see a purple gradient page with the diagnostic tool!

### 5. Run Tests

#### Test I2C First:
1. Click the **"Run I2C Test"** button
2. Wait 2-3 seconds
3. Look at the results:
   - ✅ **Green** = Working!
   - ❌ **Red** = Problem detected

#### Then Test UART:
1. Click **"115200"** baud rate button
2. Click **"Start UART Monitor"**
3. Watch the black terminal area for data
4. If no data after 10 seconds, try clicking other baud rates (9600, 57600, etc.)

### 6. Read the Diagnosis

Scroll down to see automatic diagnosis:
- Yellow box = Warning/Issue identified
- Green box = Good news
- Recommendations tell you exactly what to do next

## Troubleshooting

### "Can't connect to GY601-Diagnostic WiFi"

1. Wait 20 seconds after plugging in USB
2. Make sure ESP has power (built-in LED should be on)
3. Try unplugging and replugging USB
4. Check WiFi on your device is turned on

### "Upload failed" or "Port not found"

```bash
# Check what port your device is on
pio device list

# If it's on a different port, use:
pio run -t upload --upload-port COMX  # Replace X with your port number
```

### "Page doesn't load" or shows errors

Make sure you uploaded BOTH commands:
```bash
pio run -t upload --upload-port COM3       # ← Firmware
pio run -t uploadfs --upload-port COM3     # ← Web files (DON'T SKIP!)
```

### "No I2C devices found"

Check your wiring:
- [ ] VCC to 3.3V (NOT 5V!)
- [ ] GND to GND
- [ ] SDA to D2
- [ ] SCL to D1
- [ ] Wires are making good contact

## What to Expect

### If I2C Works ✅

You'll see:
```
✅ IMU (ICM-45686) - 0x68
   Registers showing non-zero values
```

**Next:** Configure SlimeVR firmware!

### If I2C Fails (Most Likely) ❌

You'll see:
```
❌ IMU (ICM-45686) - 0x68
   All registers return 0x00
```

**Next:** Test UART output!

### If UART Works ✅

You'll see hex data streaming:
```
55 53 12 34 56 78 9A BC DE F0
[ANGLE] Roll: 12.34° Pitch: 45.67°
```

**Next:** Write custom UART driver for SlimeVR

### If Both Fail ❌

**Next:** Replace module with bare ICM-45686 breakout board

## Complete Command Reference

```bash
# Navigate to project
cd D:\Project\Jonathan\SlimeVR-Tracker-ESP-main\web_diagnostic

# Upload everything (both commands needed!)
pio run -t upload --upload-port COM3
pio run -t uploadfs --upload-port COM3

# If you need to check the serial output for debugging
pio device monitor --port COM3 --baud 115200
```

## Files to Read

- **WEB_DIAGNOSTIC_GUIDE.md** - Detailed visual guide with screenshots
- **NEXT_STEPS.md** - What to do based on results
- **INVESTIGATION_STATUS.md** - Technical background

## Questions?

The web interface will guide you! Just:
1. Run the tests
2. Read the diagnosis section
3. Follow the recommendations

Everything is automatic - no need to interpret cryptic serial output! 🎉
