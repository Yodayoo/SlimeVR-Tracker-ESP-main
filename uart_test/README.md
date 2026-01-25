# GY-601N1 UART Test Tool

This tool tests if the GY-601N1 module outputs sensor data via UART instead of I2C.

## Background

The GY-601N1 has an onboard GD32E23x MCU that blocks direct I2C access to the ICM-45686 sensor. Some variants of similar modules output precomputed angles via UART using the WitMotion protocol.

## Hardware Setup

Connect the module to your ESP8266 (D1 Mini):

```
GY-601N1 VCC  -> ESP 3.3V
GY-601N1 GND  -> ESP GND
GY-601N1 TX   -> ESP D0 (GPIO16/RX2)
GY-601N1 RX   -> ESP D4 (GPIO2/TX2)  [optional]
GY-601N1 SDA  -> (leave unconnected)
GY-601N1 SCL  -> (leave unconnected)
```

## Build and Upload

```bash
cd uart_test
pio run -t upload
pio device monitor
```

## Expected Output

### If the module outputs UART data:
```
====================================================================
       UART TEST TOOL - GY-601N1 Module
====================================================================
  RX Pin: D0 (GPIO16)   Baud: 115200
====================================================================

  Waiting for UART data from GY-601N1...
  (Press 'b' to try next baud rate)

--------------------------------------------------------------------
[SUCCESS] Data detected on UART!
--------------------------------------------------------------------
  55 53 12 34 56 78 9a bc de f0 01
  [ANGLE] Roll: 12.34°  Pitch: 45.67°  Yaw: 89.01°
```

### If no data is detected:
```
[INFO] No UART data detected yet...
       Current baud: 115200 (press 'b' to try next)
```

## Troubleshooting

1. **No data detected**:
   - Try different baud rates by pressing 'b' in the serial monitor
   - Check wiring connections
   - Verify the module has power (VCC = 3.3V)
   - Try swapping TX/RX pins

2. **Garbage data**:
   - Wrong baud rate - press 'b' to cycle through: 9600, 115200, 57600, 19200, 38400
   - Check if ESP is using 3.3V logic (GY-601N1 may output 5V)

3. **Module doesn't output UART**:
   - This module variant may not support UART output
   - Consider replacing with a bare ICM-45686 breakout board

## WitMotion Protocol

If data is detected, the tool will automatically decode WitMotion packets:

- **Header**: `0x55`
- **Packet types**:
  - `0x51` - Acceleration
  - `0x52` - Angular velocity (gyro)
  - `0x53` - Angles (roll, pitch, yaw)
  - `0x54` - Magnetic field

Data format: 11 bytes per packet
- Byte 0: Header (0x55)
- Byte 1: Type (0x51-0x54)
- Bytes 2-7: 3× int16_t values (6 bytes)
- Bytes 8-10: Reserved/checksum

## Next Steps

### If UART works:
- Write a custom sensor driver for SlimeVR that reads UART instead of I2C
- Note: Precomputed angles are less accurate than raw sensor data

### If UART doesn't work:
- Replace the GY-601N1 with a bare ICM-45686 breakout board
- Or attempt hardware bypass (solder directly to sensor I2C pads)

## References

- [WitMotion Protocol Docs](https://wit-motion.gitbook.io/witmotion-sdk/)
- [EEVBlog Forum Thread](https://www.eevblog.com/forum/projects/gy-601n1-accelerometer-module-how-can-i-communicate-with-it/)
