# SlimeVR Tracker - ESP8266 Build Progress

## Hardware Configuration
- **Board**: Wemos D1 Mini (ESP8266)
- **IMU**: ICM-45686 (physical hardware)
- **Driver**: ICM-42688P (substitute - compatible register map)
- **I2C Speed**: 100kHz (forced for hardware stability)
- **I2C Pins**: SDA=D2(GPIO4), SCL=D1(GPIO5)
- **Sensor Address**: 0x68
- **Magnetometer**: 0x7e (detected)

## Project Status

### Current State: ⚠️ Using ICM-42688P Driver Substitute
All C++20 to C++17 compatibility issues have been resolved. The firmware compiles successfully. ICM-45686 native driver was attempted but failed - reverting to ICM-42688P substitute which is known to work.

#### ICM-45686 Native Driver Issue (2026-01-16)
**Problem**: ICM-45686 WHO_AM_I register returns 0x00 instead of expected 0xe9
- I2C scan successfully detects sensor at 0x68 and magnetometer at 0x7e
- But reading WHO_AM_I register (0x72) returns 0x00, preventing initialization
- Error: `[ERROR] [ICM-45686:0] Sensor not detected, expected reg 0x72 = 0xe9 but got 0x00`

**Attempted Fixes** (All Failed):
1. Soft reset in `detected()` method with 50ms delay
2. Soft reset in `checkPresent()` static method with 50ms delay
3. Extended delays (150ms pre-reset + 100ms post-reset)
4. I2C initialization delay (100ms in I2CWireSensorInterface.cpp)

**Conclusion**: ICM-45686 native driver incompatible with this hardware variant

**Working Solution**: Use ICM-42688P driver (same chip family, compatible register map)
- Configured in `platformio.ini`: `IMU=IMU_ICM42688P`
- This was the original working configuration
- Ready for compilation and upload

### Completed Work

#### 1. C++20 to C++17 Language Feature Conversion
The latest SlimeVR firmware uses C++20 features, but ESP8266 requires C++17 due to WiFi stack (BearSSL/LwIP) header incompatibilities.

**Files Modified for C++17 Compatibility:**

1. **src/sensorinterface/SensorInterfaceManager.h**
   - Added SFINAE helper `has_init` to replace `requires` expression
   - Replaced `std::map::contains()` with `find() != end()`
   - Unwrapped nested namespace syntax

2. **src/sensors/SensorBuilder.h**
   - Added SFINAE helper `has_checkPresent_returning_SensorTypeID`
   - Replaced `requires { std::same_as<...> }` with type trait checks

3. **src/sensors/softfusion/softfusionsensor.h**
   - Added SFINAE helper `has_WhoAmI_values`
   - Replaced `requires { SensorType::Regs::WhoAmI::values.size() }`

4. **src/sensors/softfusion/imuconsts.h**
   - Added multiple SFINAE helpers:
     - `has_bulkRead_int32` - Detects 32-bit sensor data support
     - `has_getDirectTemp` - Detects direct temperature reading
     - `has_readAux` - Detects auxiliary sensor (magnetometer) support
     - `has_Supports9ByteMag_member` - Detects 9-byte mag format

5. **src/sensors/softfusion/runtimecalibration/MotionlessCalibrationStep.h**
   - Added SFINAE helper `has_MotionlessCalibrationData`
   - Unwrapped nested namespace syntax

6. **src/sensors/softfusion/CalibrationBase.h**
   - Added SFINAE helper `has_MotionlessCalibrationData_type`
   - Unwrapped nested namespace syntax

7. **src/sensors/softfusion/runtimecalibration/RuntimeCalibration.h**
   - Added `combineFlags()` helper function for constexpr enum operations
   - Fixed `PrintAllCalibration` constexpr initialization

8. **Multiple files** - Unwrapped nested namespace syntax from C++20 style:
   ```cpp
   // From:
   namespace SlimeVR::Sensors::RuntimeCalibration {

   // To:
   namespace SlimeVR {
   namespace Sensors {
   namespace RuntimeCalibration {
   ```

#### 2. Build Configuration (platformio.ini)
Key settings:
```ini
build_flags =
  -O2
  -std=gnu++17                    # C++17 standard
  -fpermissive                    # Relaxed error checking
  -D BOARD=BOARD_WEMOSD1MINI
  -D IMU=IMU_ICM42688P            # ICM-42688P substitute for ICM-45686
  -D I2C_SPEED=100000             # 100kHz I2C for stability
  -D PIN_IMU_SDA=D2               # GPIO4
  -D PIN_IMU_SCL=D1               # GPIO5
  -D PRIMARY_IMU_ADDRESS_0=0x68   # I2C address
  -D GIT_REV=\"ICM45686-C++17\"   # Build version
```

#### 3. ICM-45686 Sensor Detection Attempts (Failed)
**Files Modified (still contain soft reset code, but not used with ICM-42688P):**

1. **src/sensors/softfusion/softfusionsensor.h** (lines 66-76, 411-423)
   - Added soft reset attempts in both `detected()` and `checkPresent()` methods
   - Detects ICM-45xxx series using `constexpr` check (WHO_AM_I reg == 0x72)
   - Writes 0x03 to register 0x7f to trigger soft reset
   - Multiple delay variations tested (50ms, 100ms, 150ms+100ms)
   - **Result**: All attempts failed, WHO_AM_I still returns 0x00

2. **src/sensorinterface/I2CWireSensorInterface.cpp** (lines 59-62)
   - Added 100ms delay after `Wire.begin()` for ESP8266
   - **Result**: Did not resolve ICM-45686 detection issue

### Current Status
- ✅ Compiles successfully with C++17
- ✅ Using ICM-42688P driver substitute (known working)
- ❌ ICM-45686 native driver non-functional (WHO_AM_I returns 0x00)
- ⏳ Ready for compilation and upload with ICM-42688P driver

## Technical Details

### SFINAE Pattern Used
All C++20 `requires` expressions were replaced with C++17-compatible SFINAE helpers following this pattern:

```cpp
template <typename T>
class has_feature {
    template <typename U>
    static auto test(int) -> decltype(/* expression to test */, std::true_type{});
    template <typename>
    static std::false_type test(...);
public:
    static constexpr bool value = decltype(test<T>(0))::value;
};
```

### Why C++17 is Required
The ESP8266 WiFi stack headers (BearSSL, LwIP) have code patterns that trigger errors in C++20 strict mode. While some ESP32 builds can use C++20, ESP8266 must remain on C++17.

## Build Instructions

### Prerequisites
- PlatformIO installed at: `~/.platformio/penv/Scripts/platformio.exe`
- Working directory: `d:\Projects\SlimeVR-Tracker-ESP-main\SlimeVR-Tracker-ESP-main`

### Clean Build and Upload (Recommended)
```bash
~/.platformio/penv/Scripts/platformio.exe run --target clean
~/.platformio/penv/Scripts/platformio.exe run --target upload
```

### Quick Upload (if already compiled)
```bash
~/.platformio/penv/Scripts/platformio.exe run --target upload
```

### Monitor Serial Output
```bash
~/.platformio/penv/Scripts/platformio.exe device monitor
```

## Next Steps

1. **Compile and Upload**: Run clean build with ICM-42688P driver
   ```bash
   ~/.platformio/penv/Scripts/platformio.exe run --target clean
   ~/.platformio/penv/Scripts/platformio.exe run --target upload
   ```
2. **Monitor Output**: Watch serial monitor for sensor detection
   ```bash
   ~/.platformio/penv/Scripts/platformio.exe device monitor
   ```
3. **Expected Behavior**:
   - I2C scan finds devices at 0x68 (sensor) and 0x7e (magnetometer)
   - Sensor detected as ICM-42688P (firmware shows ICM42688)
   - Sensor status shows `is working: true, had data: true`
   - No detection errors

## Post-Upload Verification

### Expected Serial Output (With ICM-42688P Driver)
```
[INFO ] [SlimeVR] SlimeVR v0.6.2-FIX starting up...
[INFO ] [Configuration] Loaded configuration
[INFO ] I2C (@ D2(4) : D1(5)): I2C device found at address 0x68!
[INFO ] I2C (@ D2(4) : D1(5)): I2C device found at address 0x7e!
[INFO ] [SensorManager] Sensor 0: ICM-42688P initialized successfully
[INFO ] [SerialCommands] Sensor[0]: ICM42688 (...) is working: true, had data: true
```

### Error When Using ICM-45686 Driver (Not Recommended)
```
[ERROR] [ICM-45686:0] Sensor not detected, expected reg 0x72 = 0xe9 but got 0x00
[INFO ] [SensorManager] 0 sensor(s) configured
[INFO ] [SerialCommands] Sensor[0]: ICM45686 (...) is working: false, had data: false
```

### Troubleshooting
- **I2C timeout errors**: Check physical connections and pullup resistors (2.2kΩ - 4.7kΩ)
- **Sensor not found at 0x68**: Check wiring, verify sensor power (3.3V)
- **Sensor not working**: Ensure `platformio.ini` has `IMU=IMU_ICM42688P` (not ICM45686)
- **WiFi fails**: Check network credentials in configuration or use SmartConfig

## Configuration Files

### defines.h
Default configuration (can be overridden in platformio.ini):
```cpp
#define IMU IMU_AUTO
#define SECOND_IMU IMU_AUTO
#define BOARD BOARD_SLIMEVR_V1_2
#define IMU_ROTATION DEG_270
#define BATTERY_MONITOR BAT_EXTERNAL
```

### platformio.ini Overrides
The build flags override these defaults:
- `BOARD=BOARD_WEMOSD1MINI`
- `IMU=IMU_ICM42688P`

## References
- SlimeVR Documentation: https://docs.slimevr.dev/
- Firmware Configuration Guide: https://docs.slimevr.dev/firmware/configuring-project.html
- ICM-45686 Datasheet: (using ICM42688P driver as substitute)

## Development History

### Phase 1: C++20 to C++17 Conversion
- **Date**: 2026-01-16 (initial)
- **Issue**: Latest SlimeVR firmware uses C++20 features incompatible with ESP8266
- **Root Cause**: ESP8266 WiFi stack (BearSSL/LwIP) headers incompatible with C++20 strict mode
- **Solution**: Systematic conversion using SFINAE helpers to replace `requires` expressions
- **Result**: ✅ Firmware compiles successfully

### Phase 2: ICM-45686 Native Driver Attempts (Failed)
- **Date**: 2026-01-16 (later same day)
- **Issue**: WHO_AM_I register returns 0x00 instead of 0xe9
- **Symptoms**:
  - I2C scan successfully finds sensor at 0x68 and magnetometer at 0x7e
  - But initialization fails with "Sensor not detected" error
  - WHO_AM_I register (0x72) consistently returns 0x00
- **Attempted Solutions** (All Failed):
  1. Soft reset in `detected()` method (50ms delay)
  2. Soft reset in `checkPresent()` static method (50ms delay)
  3. Extended delays (150ms pre-reset + 100ms post-reset)
  4. I2C initialization delay (100ms after Wire.begin())
- **Files Modified** (soft reset code remains but unused):
  - `src/sensors/softfusion/softfusionsensor.h` (lines 66-76, 411-423)
  - `src/sensorinterface/I2CWireSensorInterface.cpp` (lines 59-62)
- **Conclusion**: ICM-45686 native driver incompatible with hardware
- **Status**: ❌ Native driver abandoned, reverting to ICM-42688P substitute

### Phase 3: ICM-42688P Driver Substitute (Working Solution)
- **Date**: 2026-01-16 (end of day)
- **Solution**: Use ICM-42688P driver for ICM-45686 hardware
- **Rationale**:
  - Same chip family with compatible register map
  - Previously confirmed working by user
  - ICM-42688P WHO_AM_I register works correctly
- **Configuration**: `platformio.ini` set to `IMU=IMU_ICM42688P`
- **Status**: ✅ Ready for compilation and upload

### Summary of All Changes

**Language Compatibility (C++17)**:
- Added 8 SFINAE helper classes across 6 files
- Unwrapped nested namespace declarations
- Fixed constexpr enum operations
- Replaced `std::map::contains()` with `find() != end()`

**Hardware Support (ICM-45686)**:
- Using ICM-42688P driver substitute (compatible, working)
- I2C at 100kHz for stability
- Initialization delays added (100ms after Wire.begin())
- Soft reset code added but not triggered by ICM-42688P driver

**Current Status**: Firmware ready for upload with ICM-42688P driver
