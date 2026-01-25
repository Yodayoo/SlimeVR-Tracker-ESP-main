# SlimeVR Tracker - ICM Sensor Investigation Plan

## Problem Statement

**Symptom:** The IMU sensor is detected on the I2C bus but fails chip identification.

**Observed Behavior:**
```
[DBG] I2C device found at address 0x68 (Sensor)
[DBG] I2C device found at address 0x7e (Magnetometer)
[ERROR] expected reg 0x72 = 0xe9 but got 0x00
[INFO] Sensor ICM45686 is working: false, had data: false
```

**Root Cause (from community research):**
The GY-601N1 module contains a genuine ICM-45686 chip, but **lacks an external clock oscillator**. The SlimeVR firmware assumes an external clock is attached and configures the chip accordingly. When the chip tries to use a non-existent external clock, it fails to initialize properly, causing register reads to return 0x00.

---

## Current Setup

### Hardware
| Component | Details |
|-----------|---------|
| MCU | Wemos D1 Mini (ESP8266) |
| IMU Module | GY-601N1 (ICM-45686, NO external clock) |
| I2C Speed | 100 kHz |
| I2C Pins | D1 (SCL/GPIO5), D2 (SDA/GPIO4) |
| Detected Address | 0x68 (standard IMU address) |

### Software
| Setting | Value |
|---------|-------|
| Firmware | SlimeVR v0.6.2-FIX |
| C++ Standard | gnu++17 |
| Current Driver | IMU_ICM42688P (incorrect - needs ICM45686) |
| PlatformIO | ESP8266 platform |

### Repository
- GitHub: https://github.com/Yodayoo/SlimeVR-Tracker-ESP-main
- Branch: main

---

## Root Cause Analysis

### Why WHO_AM_I Returns 0x00

1. The ICM-45686 driver writes external clock configuration registers
2. The chip tries to use an external clock that doesn't exist
3. The chip enters an undefined/error state
4. All register reads return 0x00

### The GY-601N1 Module Reality
| Feature | Status |
|---------|--------|
| Chip | ICM-45686 (genuine) |
| External Clock | **NOT PRESENT** |
| Onboard MCU | GD32E23x (for UART mode only) |
| I2C/SPI Pins | Direct to ICM chip |

---

## The Solution

### Required Changes

**1. Change IMU driver in platformio.ini:**
```ini
-D IMU=IMU_ICM45686    ; Change from IMU_ICM42688P
```

**2. Disable external clock in src/globals.h (line ~57):**
```cpp
#define IMU_USE_EXTERNAL_CLOCK false
```

**3. (If needed) Comment out clock config in src/sensors/softfusion/drivers/icm45686.h:**
```cpp
//m_RegisterInterface.writeReg(Regs::Pin9Config::reg, Regs::Pin9Config::value);
//m_RegisterInterface.writeReg(Regs::RtcConfig::reg, Regs::RtcConfig::value);
```

### Alternative: Use Community "noclk" Firmware
- https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP/tree/optimized-params-v2-noclk

---

## Test Protocol

### Test 1: Verify I2C Communication
**Status:** PASS - Device detected at 0x68

### Test 2: Apply External Clock Fix
**Steps:**
1. Change `platformio.ini`: `IMU=IMU_ICM45686`
2. Edit `src/globals.h`: Set `IMU_USE_EXTERNAL_CLOCK false`
3. Compile and upload

### Test 3: Verify Sensor Initialization
**Expected Output:**
```
[INFO] Sensor ICM45686 is working: true, had data: true
```

### Test 4: Verify Motion Data
**Check:** Sensor provides gyro/accel data in SlimeVR Server

---

## Execution Steps

1. **Modify platformio.ini** - Set `IMU=IMU_ICM45686`
2. **Modify globals.h** - Set `IMU_USE_EXTERNAL_CLOCK false`
3. **Compile:** `~/.platformio/penv/Scripts/platformio.exe run --target upload`
4. **Monitor:** `~/.platformio/penv/Scripts/platformio.exe device monitor`
5. **Verify** sensor works in SlimeVR Server

---

## Expected Outcome

After disabling external clock:
- WHO_AM_I at 0x72 should return 0xe9
- Sensor should initialize and provide motion data
- **Note:** Expect more drift than modules with external clock (community reports)

---

## Important Notes

### Drift Warning
> "Because those modules don't have an external clock, that ICM45686 is going to have more drift than the Mumo modules. They'll track the same, but drift times will be more often."

### Battery Drain
The onboard MCU and LED on GY-601N1 cause additional battery drain compared to simpler modules.

### Quality Alternative
For better performance, consider official SlimeVR Mumo modules with proper external clock:
https://shop.slimevr.dev/products/slimevr-mumo-breakout-module-v1-icm-45686-qmc6309

---

## References

See [RESEARCH_REFERENCES.md](RESEARCH_REFERENCES.md) for full community research and Reddit thread analysis.
