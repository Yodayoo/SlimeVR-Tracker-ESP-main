# Next Steps - GY-601N1 Investigation

## Current Status

**Problem identified:** The GY-601N1 module has an onboard GD32E23x MCU that intercepts I2C communication, preventing direct access to the ICM-45686 sensor.

**Evidence:** I2C scan finds devices at 0x68 (IMU) and 0x7E (MAG), but all register reads return 0x00.

## What to Do Now

### Option A: Web Interface (Recommended - Easy to Use! 🎯)

Use the visual web-based diagnostic tool for the best experience:

```bash
cd web_diagnostic
pio run -t upload
pio run -t uploadfs
```

Then:
1. Connect to WiFi: `GY601-Diagnostic` (password: `diagnose123`)
2. Open browser: **http://192.168.4.1**
3. Click buttons to run I2C and UART tests
4. See results visually with color-coded status!

**Benefits:**
- Easy to understand visual interface
- No need to read serial output
- Run both I2C and UART tests from one place
- Real-time monitoring with statistics
- Automatic diagnosis and recommendations

See `web_diagnostic/README.md` for details.

---

### Option B: Command Line Tools

If you prefer terminal/serial monitor:

#### Step 1: Test UART Output

Some GY-601N1 variants output precomputed sensor data via UART. Test this before buying new hardware.

**Hardware Setup:**
```
GY-601N1 VCC -> ESP 3.3V
GY-601N1 GND -> ESP GND
GY-601N1 TX  -> ESP D0 (GPIO16)
GY-601N1 RX  -> ESP D4 (GPIO2)     [optional]
```

**Run the Test:**
```bash
cd uart_test
pio run -t upload
pio device monitor
```

**What to Look For:**

Success Case:
```
[SUCCESS] Data detected on UART!
  55 53 12 34 56 78 9a bc de f0 01
  [ANGLE] Roll: 12.34°  Pitch: 45.67°  Yaw: 89.01°
```

Failure Case:
```
[INFO] No UART data detected yet...
       Current baud: 115200 (press 'b' to try next)
```

**If UART Works**

You'll need to:
1. Write a custom SlimeVR sensor driver that reads from UART
2. Parse WitMotion protocol packets
3. Note: Precomputed angles are less accurate than raw IMU data

**If UART Doesn't Work:** Proceed to Step 2.

---

### Step 2: Replace the Module (Recommended)

**Buy:** Bare ICM-45686 or ICM-42688 breakout board WITHOUT an intermediary MCU.

**Options:**
- [Amazon: ICM-45686 Breakout](https://www.amazon.com/ICM-45686-Accelerometer-Gyroscope-Breakout-Compatible/dp/B0FP2VBG39) (~$15)
- Search AliExpress for "ICM-45686 breakout" or "ICM-42688 module"
- **Avoid:** Any module with "GY-" prefix or mentions of "UART output"

**What to verify before buying:**
- Direct I2C or SPI interface (no MCU)
- Datasheet matches TDK/Invensense specs
- Reviews mention I2C communication working

---

### Step 3: Hardware Bypass (Advanced)

**Warning:** Requires micro-soldering skills. High risk of damage.

If you want to keep the GY-601N1:
1. Locate the ICM-45686 chip's I2C pins (requires magnification)
2. Solder fine wires directly to SDA/SCL pads on the chip
3. Bypass the GD32 MCU entirely

**Not recommended unless:**
- You have experience with SMD soldering
- You have a backup module
- You want to learn/experiment

---

## Summary

```
┌─────────────────────────────────────────────────────────┐
│  DECISION TREE                                          │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  1. Test UART (uart_test/)                             │
│     ├── Works? → Write custom UART driver              │
│     └── Fails? → Go to step 2                          │
│                                                         │
│  2. Replace module with bare ICM breakout              │
│     └── ~$15, works with existing SlimeVR drivers      │
│                                                         │
│  3. (Optional) Hardware bypass                         │
│     └── Risky, only if you like challenges             │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Questions?

- See `INVESTIGATION_STATUS.md` for full technical details
- See `uart_test/README.md` for UART testing documentation
- See `i2c_diagnostic/` for I2C diagnostic tool

## Session Command

When asking Claude to continue, use:
```
Continue SlimeVR tracker investigation

Project: https://github.com/Yodayoo/SlimeVR-Tracker-ESP-main

Current status: UART test tool created and ready.
Read NEXT_STEPS.md for what to do.
```
