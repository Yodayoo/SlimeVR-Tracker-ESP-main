# I2C Diagnostic Tool

Web-based diagnostic tool to isolate GY-601N1 / ICM-45686 communication issues.

## What This Tool Tests

| Test | Purpose |
|------|---------|
| I2C Bus Scan | Find all devices on the bus |
| IMU Register Read (0x68) | Test if IMU responds with data |
| MAG Register Read (0x7E) | Test if magnetometer responds |
| WHO_AM_I Comparison | Identify which chip is present |

## How to Use

### 1. Build and Upload

```bash
cd i2c_diagnostic
pio run -t upload
```

Or from parent directory:
```bash
pio run -t upload -d i2c_diagnostic
```

### 2. Connect to WiFi

- **SSID:** `I2C_Diagnostic`
- **Password:** `diagnose123`

### 3. Open Web Interface

Open your browser to: **http://192.168.4.1**

### 4. Run Tests

Click "Run All Tests" button and observe results.

## Understanding Results

### Good Signs ✓
- Devices found at expected addresses (0x68, 0x7E)
- Non-zero register values (shown in green)
- WHO_AM_I matches expected value

### Bad Signs ✗
- All registers return 0x00 (shown in red)
- No devices found on scan
- Address found but no data returned

## Diagnosis Matrix

| IMU Found | IMU Data | MAG Found | MAG Data | Diagnosis |
|-----------|----------|-----------|----------|-----------|
| ✗ | - | ✗ | - | Wiring problem |
| ✓ | ✓ | - | - | IMU working! |
| ✓ | ✗ | ✓ | ✓ | IMU chip issue (not I2C bus) |
| ✓ | ✗ | ✓ | ✗ | Module-level I2C problem |
| ✓ | ✗ | ✗ | - | IMU issue (no MAG to compare) |

## Wiring Reference

| GY-601N1 | Wemos D1 Mini |
|----------|---------------|
| VCC | 3.3V |
| GND | GND |
| SDA | D2 (GPIO4) |
| SCL | D1 (GPIO5) |

## Expected WHO_AM_I Values

| Chip | Register | Expected |
|------|----------|----------|
| ICM-45686 | 0x72 | 0xE9 |
| ICM-42688 | 0x75 | 0x47 |
| BMI323 | 0x00 | 0x43 |
