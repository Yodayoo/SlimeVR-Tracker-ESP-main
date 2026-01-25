# USB Diagnostic Tool (Recommended!)

The simplest way to diagnose your GY-601N1 module - no WiFi setup needed!

## Why Use This?

✅ **Simple** - Just upload and use serial monitor
✅ **No WiFi** - USB connection only
✅ **Color-coded** - Easy to read results
✅ **Interactive** - Menu-driven interface
✅ **Fast** - Instant feedback

## Quick Start

### 1. Upload Firmware

```bash
cd usb_diagnostic
pio run -t upload --upload-port COM3
```

### 2. Open Serial Monitor

```bash
pio device monitor --port COM3 --baud 115200
```

Or use any serial terminal (PuTTY, Arduino IDE Serial Monitor, etc.)

### 3. Connect Hardware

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

### 4. Use the Menu

Press keys to run tests:
- **`i`** - Run I2C diagnostic
- **`u`** - Start UART monitor
- **`b`** - Change baud rate
- **`s`** - Stop UART monitor
- **`h`** - Show help menu

## What You'll See

### Main Menu
```
======================================================================
        GY-601N1 DIAGNOSTIC TOOL - USB MODE
======================================================================

  Hardware:
    SDA: D2 (GPIO4)   SCL: D1 (GPIO5)   I2C: 100kHz
    RX:  D0 (GPIO16)  TX:  D4 (GPIO2)   UART: Variable

----------------------------------------------------------------------

  MENU:
    [i] - Run I2C diagnostic test
    [u] - Start UART monitor
    [b] - Change UART baud rate (when monitoring)
    [s] - Stop UART monitor
    [c] - Clear screen
    [h] - Show this menu

======================================================================
```

### I2C Test Results

When you press **`i`**, you'll see:

```
======================================================================
  I2C BUS SCAN
======================================================================

  Device found: 0x68 - IMU (ICM-45686/42688/BMI323)

  Register Test Results:
----------------------------------------------------------------------
  Register                 Addr    Value   Expected   Status
----------------------------------------------------------------------
  WHO_AM_I (ICM45686)      0x72    0x00    0xE9       ZERO
  WHO_AM_I (ICM42688)      0x75    0x00    0x47       ZERO
  WHO_AM_I (BMI323)        0x00    0x00    0x43       ZERO
  PWR_MGMT0                0x4E    0x00     -         -
  REG_BANK_SEL             0x7F    0x00     -         -
----------------------------------------------------------------------

 FAIL  All registers return 0x00 - No communication!

======================================================================
  DIAGNOSIS
======================================================================

  [!] MODULE-LEVEL I2C PROBLEM

  Problem:
    Both IMU (0x68) and Magnetometer (0x7E) are found,
    but both return all zeros.

  Root Cause:
    The GY-601N1 has an onboard GD32E23x MCU that blocks
    direct I2C access to the sensors.

  Solutions:
    1. Test UART output (press 'u' to start UART monitor)
    2. Replace with bare ICM-45686 breakout board (~$15)
    3. Hardware bypass (solder to sensor I2C pads - advanced)

======================================================================
```

### UART Monitor

When you press **`u`**, you'll see:

```
======================================================================
  UART MONITOR
======================================================================

  Baud rate: 115200
  Listening on D0 (GPIO16)

  Press 'b' to change baud, 's' to stop, 'c' to clear
----------------------------------------------------------------------

  [SUCCESS] UART data detected!

55 53 A1 2B 34 5C 78 9A BC DE F0 01 02 03 04 05
12 34 56 78 9A BC DE F0 11 22 33 44 55 66 77 88

  [Stats] Bytes: 1247 | Baud: 115200
```

Or if no data:
```
  [Waiting...] No data yet. Current baud: 115200 - Press 'b' to try next
```

## Color Coding

(If your terminal supports ANSI colors):

- 🟢 **Green** = Success/Data detected
- 🔴 **Red** = Error/Zero values
- 🟡 **Yellow** = Warning/Info
- 🔵 **Cyan** = Headers/Status
- ⚪ **White** = Normal text

## Troubleshooting

### Colors don't show

Some terminals don't support ANSI colors. Try:
- **PuTTY** (Windows) - ✅ Supports colors
- **Arduino IDE Serial Monitor** - ❌ No colors (but still works!)
- **VS Code Terminal** - ✅ Supports colors
- **Windows Terminal** - ✅ Supports colors

Colors are optional - the tool works fine without them!

### Can't type commands

Make sure:
- Serial monitor is set to **115200 baud**
- "Send on Enter" or "Newline" mode is enabled
- Try pressing Enter after typing a command

### Upload fails

```bash
# Check your port
pio device list

# Upload with correct port
pio run -t upload --upload-port COMX  # Replace X with your port
```

## Commands Quick Reference

| Key | Action |
|-----|--------|
| `i` | Run I2C scan and diagnostic |
| `u` | Start UART monitor |
| `b` | Cycle through baud rates (9600 → 115200 → 57600 → 19200 → 38400) |
| `s` | Stop UART monitoring |
| `c` | Clear screen and show menu |
| `h` | Show help menu |

## Example Workflow

1. **Upload firmware:**
   ```bash
   pio run -t upload --upload-port COM3
   ```

2. **Open monitor:**
   ```bash
   pio device monitor --port COM3 --baud 115200
   ```

3. **Test I2C:**
   - Press `i` and hit Enter
   - Read the diagnosis

4. **Test UART:**
   - Press `u` and hit Enter
   - Watch for data
   - If no data, press `b` to try other baud rates
   - Press `s` to stop

5. **Follow recommendations:**
   - Tool tells you exactly what to do next!

## Next Steps

Based on your results:

### ✅ If I2C works
- Configure SlimeVR firmware
- Your module is fine!

### ⚠️ If I2C fails but UART works
- Write custom UART driver for SlimeVR
- Less accurate than raw sensor data

### ❌ If both fail
- Replace GY-601N1 with bare ICM-45686 breakout (~$15)
- Look for modules without "GY-" prefix
- Ensure direct I2C/SPI access (no MCU)

## Advantages

| Feature | USB Tool | Web Tool | Command Line |
|---------|----------|----------|--------------|
| WiFi setup needed | ❌ No | ✅ Yes | ❌ No |
| Visual interface | 🟡 Colors | ✅ Full GUI | ❌ Plain text |
| Easy to use | ✅ Simple | ✅ Simple | 🟡 Requires knowledge |
| Interactive | ✅ Menu | ✅ Buttons | ❌ Manual |
| Mobile friendly | ❌ No | ✅ Yes | ❌ No |
| **Recommended** | **🏆 BEST** | Good | Advanced users |

## See Also

- `QUICK_START.md` - Quick start guide
- `NEXT_STEPS.md` - What to do after testing
- `INVESTIGATION_STATUS.md` - Technical background
