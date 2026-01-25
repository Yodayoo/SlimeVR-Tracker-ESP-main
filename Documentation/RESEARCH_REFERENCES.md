# Research References - GY-601N1 / ICM Sensor Investigation

## Reference URLs
1. https://www.reddit.com/r/SlimeVR/comments/1q8vd2z/sanity_check_gy601n1_icm45686_compatible/
2. https://www.reddit.com/r/SlimeVR/comments/1lfnqed/unsure_which_imu_i_have/
3. https://www.reddit.com/r/SlimeVR/comments/1oh9uy6/has_anyone_got_this_unit_to_work_in_a_build_i/
4. https://docs.slimevr.dev/diy/tracker-schematics.html
5. https://www.eevblog.com/forum/projects/gy-601n1-accelerometer-module-how-can-i-communicate-with-it/
6. https://docs.slimevr.dev/diy/imu-comparison.html
7. https://docs.slimevr.dev/common-issues.html

PDFs saved in: `Documentation/reference/`

---

## CRITICAL FINDING: The Real Problem

### The GY-601N1 Module IS ICM-45686 - But Missing External Clock!

The Reddit threads reveal the actual issue is **NOT** a wrong chip, but a **missing external clock oscillator**.

**Key Quote (Reddit thread 3):**
> "That ICM-45686 module does not include a Crystal Oscillator, so you'll need to disable the external clock flag in the firmware for it to function correctly."

**Confirmed Working (Reddit thread 3):**
> "Yep the utility with the mod with the noclk mod worked the treat."

---

## Root Cause Analysis

### Why WHO_AM_I Returns 0x00

The ICM-45686 firmware **assumes an external clock is attached**. When the chip tries to use an external clock that doesn't exist:
1. The chip may not initialize properly
2. Register reads return 0x00 because chip is in undefined state
3. The soft reset attempts failed because the clock configuration was wrong

### The GY-601N1 Module Characteristics
| Feature | Status |
|---------|--------|
| Chip | ICM-45686 (confirmed) |
| External Clock | **NOT PRESENT** |
| Onboard MCU | GD32E23x (for UART mode) |
| I2C/SPI Pins | Direct to ICM chip |
| LED | Present (causes battery drain) |

---

## THE SOLUTION

### Option 1: Modify globals.h (Recommended)

Set `USE_EXTERNAL_CLOCK` to `false` in `src/globals.h` line 57:

```cpp
#define IMU_USE_EXTERNAL_CLOCK false  // Changed from true
```

**Source:** https://github.com/SlimeVR/SlimeVR-Tracker-ESP/blob/main/src/globals.h#L57

### Option 2: Comment Out Clock Configuration in icm45686.h

In `src/sensors/softfusion/drivers/icm45686.h`, comment out:

```cpp
//m_RegisterInterface.writeReg(Regs::Pin9Config::reg, Regs::Pin9Config::value);
//m_RegisterInterface.writeReg(Regs::RtcConfig::reg, Regs::RtcConfig::value);
```

### Option 3: Use Pre-Built "noclk" Firmware

Use the community "noclk" branch:
- https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP/tree/optimized-params-v2-noclk
- Webflasher: https://slimevr-noclk.shinebright.dev/ (unverified)

---

## Reddit Thread Summaries

### Thread 1: "Unsure which IMU I have"
**Key Points:**
- GY-601N1 PCB can contain: ICM-45686, ICM-42688, or BMI323
- Bosch font on IC = BMI323; ICM has "*458*" markings
- "The purple IMUs with the ICM-45686 have a UART chip which makes reading data near impossible"
- "The I2C/SPI pins go directly to the ICM, only UART comes from onboard MCU"
- BMI323: Not supported in mainline firmware
- ICM-45686: Firmware assumes external clock attached

**Community Solution:**
```cpp
// Comment out in icm45686.h:
//m_RegisterInterface.writeReg(Regs::Pin9Config::reg, Regs::Pin9Config::value);
//m_RegisterInterface.writeReg(Regs::RtcConfig::reg, Regs::RtcConfig::value);
```

### Thread 2: "Sanity check: GY-601N1 (ICM-45686) compatible?"
**Key Points:**
- I2C wiring: 3v3→VCC, GND→GND, GPIO5→SCL, GPIO4→SDA
- Bridge PS to VCC for I2C mode
- SA0 to GND = address 0x68 (default)
- External clocks only relevant if firmware enables them
- Firmware 0.7.0+ not compatible with webflasher, need VS Code

**Community Solution:**
> "Just set this line to false: https://github.com/SlimeVR/SlimeVR-Tracker-ESP/blob/main/src/globals.h#L57"

### Thread 3: "Has anyone got this unit to work in a build?"
**Key Points:**
- Module confirmed as ICM-45686 but NO crystal oscillator
- Module has onboard MCU and LED (battery drain)
- Need to disable external clock flag in firmware
- Some users report needing to de-solder a bridge point

**Confirmed Working:**
> "Yep the utility with the mod with the noclk mod worked the treat."

**Working Firmware:**
- https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP/tree/optimized-params-v2-noclk

---

## Chip Identification Notes

### How to Identify Chip Visually
| Chip | IC Font/Marking |
|------|-----------------|
| ICM-45686 | TDK font, "*458*" markings |
| BMI323 | Bosch font |
| ICM-42688 | TDK font, different markings |

### WHO_AM_I Register Values (when chip works)
| Chip | Register | Expected Value |
|------|----------|----------------|
| ICM-42688-P | 0x75 | 0x47 |
| ICM-45686 | 0x72 | 0xe9 |
| BMI323 | 0x00 | 0x43 |

---

## Important Warnings

### Drift with Internal Clock
> "Because those modules don't have an external clock, that ICM45686 is going to have more drift than the Mumo modules or some others. They'll track the same, but drift times will be more often than you'd expect from officials or correct modules."

### Battery Drain
> "This module also contains an onboard MCU and LED, which can cause additional battery drain."

### Quality Concerns
The official SlimeVR store sells proper ICM-45686 modules (Mumo) with external clock. AliExpress modules are cheaper but have limitations.

---

## Updated Investigation Plan

### Previous Hypothesis (INCORRECT)
~~The chip is actually ICM-42688P, not ICM-45686~~

### Corrected Understanding
The chip IS ICM-45686, but lacks an external clock oscillator. The firmware tries to use the external clock and fails.

### New Test Protocol

**Test 1: Verify Chip Identity**
Still valuable to confirm the chip type by reading WHO_AM_I registers.

**Test 2: Disable External Clock**
Modify `src/globals.h`:
```cpp
#define IMU_USE_EXTERNAL_CLOCK false
```

**Test 3: Compile and Upload**
Build with ICM_45686 driver and disabled external clock.

**Test 4: Verify Sensor Works**
Check serial output for:
```
Sensor is working: true, had data: true
```

---

## Files to Modify

1. **src/globals.h** (line ~57)
   - Set `IMU_USE_EXTERNAL_CLOCK` to `false`

2. **platformio.ini** (line 17)
   - Ensure `IMU=IMU_ICM45686` (not ICM42688P)

3. **Optional: src/sensors/softfusion/drivers/icm45686.h**
   - Comment out clock configuration lines (if globals.h change insufficient)

---

## Expected Outcome

After disabling external clock:
- WHO_AM_I at 0x72 should return 0xe9
- Sensor should initialize and provide motion data
- Expect more drift than modules with external clock
- Tracker will work but may need more frequent resets
