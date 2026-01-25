# Web-Based Diagnostic Tool for GY-601N1

A comprehensive web interface for diagnosing I2C and UART communication issues with the GY-601N1 module.

## Features

- **🔍 Visual I2C Scanner**: Scan for devices and test registers with color-coded results
- **📊 Real-time UART Monitor**: Watch UART data stream with WitMotion protocol detection
- **🎨 Beautiful Web UI**: Easy-to-understand interface with charts and status indicators
- **📱 Mobile Friendly**: Works on phones and tablets
- **🔄 Live Updates**: Real-time data streaming and statistics

## Quick Start

### 1. Build and Upload

```bash
cd web_diagnostic

# Upload firmware
pio run -t upload

# Upload web interface files
pio run -t uploadfs
```

### 2. Connect to WiFi

- **Network name:** `GY601-Diagnostic`
- **Password:** `diagnose123`

### 3. Open Web Interface

Open your browser and go to: **http://192.168.4.1**

## Hardware Connections

### For I2C Testing
```
GY-601N1 VCC -> ESP 3.3V
GY-601N1 GND -> ESP GND
GY-601N1 SDA -> ESP D2 (GPIO4)
GY-601N1 SCL -> ESP D1 (GPIO5)
```

### For UART Testing
```
GY-601N1 VCC -> ESP 3.3V
GY-601N1 GND -> ESP GND
GY-601N1 TX  -> ESP D0 (GPIO16/RX2)
GY-601N1 RX  -> ESP D4 (GPIO2/TX2)   [optional]
```

## Using the Web Interface

### I2C Testing

1. Click **"Run I2C Test"**
2. Wait for the scan to complete
3. View results:
   - ✅ Green = Device responding with data
   - ❌ Red = Device found but returns zeros
   - Register table shows detailed read results

### UART Testing

1. Select baud rate (try 9600 or 115200 first)
2. Click **"Start UART Monitor"**
3. Watch the output window for data
4. Statistics update in real-time:
   - Bytes received
   - WitMotion packets detected
   - Current baud rate
5. If no data, try different baud rates

### Understanding Results

The diagnosis section will automatically tell you:

**✅ IMU Working**
- I2C communication is fine
- Problem is in SlimeVR firmware config

**⚠️ Module-Level I2C Problem**
- GD32 MCU is blocking I2C access
- Try UART test or replace module

**❌ No Devices Found**
- Check wiring connections
- Verify power (3.3V)

## Troubleshooting

### "Failed to mount filesystem"

You need to upload the web files:
```bash
pio run -t uploadfs
```

### Can't connect to WiFi

- Make sure you're connecting to `GY601-Diagnostic`
- Password is `diagnose123`
- Wait 10-20 seconds after powering on ESP

### I2C shows no devices

1. Check wiring (SDA, SCL, VCC, GND)
2. Verify 3.3V power (not 5V)
3. Try with a known-good I2C device

### UART shows no data

1. Make sure TX is connected to D0 (GPIO16)
2. Try all baud rates (press buttons)
3. Module may not output UART data

## Technical Details

### I2C Test Process

1. Scans addresses 0x01 to 0x7F
2. For each found device:
   - Reads WHO_AM_I registers (multiple variants)
   - Reads control/status registers
   - Checks if data is non-zero
3. Provides diagnosis based on results

### UART Protocol Detection

Automatically detects WitMotion protocol:
- Header: `0x55`
- Types:
  - `0x51` - Acceleration
  - `0x52` - Angular velocity
  - `0x53` - Angles (roll, pitch, yaw)
  - `0x54` - Magnetic field

### Supported Baud Rates

- 9600 (common for WitMotion)
- 115200 (common for debug output)
- 57600
- 38400
- 19200

## Files Structure

```
web_diagnostic/
├── platformio.ini          # Build configuration
├── src/
│   └── main.cpp           # ESP8266 firmware
├── data/
│   └── index.html         # Web interface
└── README.md              # This file
```

## Advanced Features

### Real-time Monitoring

UART data updates every 500ms when monitoring is active.

### Automatic Packet Decoding

WitMotion protocol packets are automatically detected and decoded, showing:
- Roll, pitch, yaw angles
- Acceleration values
- Gyroscope data

### Smart Diagnosis

The tool analyzes test results and provides:
- Clear problem identification
- Specific recommendations
- Next steps to try

## Next Steps

Based on your test results:

1. **If I2C works:** Configure SlimeVR firmware
2. **If UART works:** Write custom UART driver
3. **If neither works:** Replace with bare ICM-45686 module

## Support

See the main project documentation:
- `INVESTIGATION_STATUS.md` - Technical details
- `NEXT_STEPS.md` - Action plan
