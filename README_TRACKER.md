# SlimeVR Tracker - ESP8266 Build Progress

## Hardware Configuration
- **Board**: Wemos D1 Mini (ESP8266)
- **IMU Module**: GY-601N1 (labeled as ICM-45686)
- **I2C Speed**: 100kHz
- **I2C Pins**: SDA=D2(GPIO4), SCL=D1(GPIO5)
- **Detected Address**: 0x68 (sensor), 0x7e (magnetometer)

## Current Status: Hardware Investigation Needed

### Problem Summary
I2C address detection works, but ALL register reads return 0x00.

```
[CHIP-ID] Before reset: 0x75=0x00, 0x72=0x00, 0x00=0x00
[CHIP-ID] After reset: 0x75=0x00, 0x72=0x00, 0x00=0x00
```

### What Works
- I2C scan finds devices at 0x68 and 0x7e
- Wire is configured with correct pins (D2/D1)
- Firmware compiles successfully

### What Doesn't Work
- Reading ANY register returns 0x00
- ICM-45686 driver: expects 0x72=0xe9, got 0x00
- ICM-42688 driver: expects 0x75=0x47, got 0x00
- Soft reset commands don't change register values

---

## Investigation Results

### Attempts Made

1. **Disabled External Clock** (community solution)
   - Set `IMU_USE_EXTERNAL_CLOCK false` in globals.h
   - Result: Still returns 0x00

2. **Tried ICM-42688 Driver**
   - Switched to `IMU=IMU_ICM42688`
   - Result: Still returns 0x00

3. **Soft Reset Sequences**
   - Wrote 0x03 to register 0x7f
   - Multiple delay combinations (50ms, 100ms, 150ms)
   - Result: Still returns 0x00

4. **Read Multiple Registers**
   - Tested WHO_AM_I for all possible chips
   - 0x75 (ICM-42688), 0x72 (ICM-45686), 0x00 (BMI323)
   - Result: ALL return 0x00

### Diagnosis

The sensor ACKs its I2C address but doesn't respond to register reads. This indicates:
1. I2C address recognition works
2. Data transfer after address fails
3. Possible hardware configuration issue on GY-601N1 module

---

## Possible Causes & Solutions

### 1. Hardware Bridge/Jumper Issue
From Reddit: "I de-soldered it and it works fine"

The GY-601N1 module may have a bridge point that needs to be removed for I2C mode to work properly. Check the board for solder bridges.

### 2. Onboard MCU Interference
The GY-601N1 has a GD32E23x MCU that may be intercepting I2C communication.

### 3. Try Community Firmware
Use the pre-built "noclk" firmware that's confirmed working:
- https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP/tree/optimized-params-v2-noclk

### 4. Use Different Module
For reliable results, consider official SlimeVR Mumo modules:
- https://shop.slimevr.dev/products/slimevr-mumo-breakout-module-v1-icm-45686-qmc6309

---

## Current Configuration

### platformio.ini
```ini
-D IMU=IMU_ICM42688
-D I2C_SPEED=100000
-D PIN_IMU_SDA=D2
-D PIN_IMU_SCL=D1
-D PRIMARY_IMU_ADDRESS_0=0x68
```

### globals.h
```cpp
#define IMU_USE_EXTERNAL_CLOCK false
```

---

## Repository
- GitHub: https://github.com/Yodayoo/SlimeVR-Tracker-ESP-main
- Branch: main

## Development History

### Phase 1: C++20 to C++17 Conversion (2026-01-16)
- Converted all C++20 features to C++17 for ESP8266 compatibility
- Result: Firmware compiles successfully

### Phase 2: WHO_AM_I Investigation (2026-01-16)
- WHO_AM_I at 0x72 returns 0x00 instead of 0xe9
- Tried soft reset sequences - failed

### Phase 3: Community Research (2026-01-25)
- Discovered GY-601N1 module lacks external clock
- Applied community solution: disabled external clock
- Still failed - all registers return 0x00

### Phase 4: I2C Deep Investigation (2026-01-25)
- Confirmed I2C address detection works
- ALL register reads return 0x00
- Issue is beyond software configuration

---

## Next Steps for User

1. **Check Hardware**
   - Look for solder bridges on GY-601N1 module
   - Check if there's a jumper to remove

2. **Try Pre-Built Firmware**
   - Use community noclk firmware
   - https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP

3. **Join SlimeVR Discord**
   - Get hardware-specific help
   - https://discord.gg/SlimeVR

4. **Consider Different Module**
   - Official Mumo modules are more reliable
   - Third-party sellers in SlimeVR Discord

---

## References

### Documentation
- [Investigation Plan](Documentation/INVESTIGATION_PLAN.md)
- [Research References](Documentation/RESEARCH_REFERENCES.md)
- PDFs in Documentation/reference/

### Community Links
- [Reddit: GY-601N1 compatible?](https://www.reddit.com/r/SlimeVR/comments/1q8vd2z/)
- [Reddit: Which IMU?](https://www.reddit.com/r/SlimeVR/comments/1lfnqed/)
- [Reddit: Unit to work?](https://www.reddit.com/r/SlimeVR/comments/1oh9uy6/)
- [Community noclk firmware](https://github.com/Shine-Bright-Meow/SlimeVR-Tracker-ESP/tree/optimized-params-v2-noclk)
