# 🎨 Web Diagnostic Tool - Visual Guide

## Why Use the Web Interface?

Instead of reading cryptic serial output, you get:

- ✅ **Visual status indicators** - See green/red immediately
- 📊 **Real-time graphs and stats** - Watch data stream live
- 🎯 **Automatic diagnosis** - Tool tells you what's wrong
- 📱 **Works on phone/tablet** - No computer needed
- 🔄 **Test both I2C and UART** - All-in-one tool

## Quick Start (3 Steps!)

### Step 1: Upload to ESP8266

```bash
cd web_diagnostic
pio run -t upload        # Upload firmware (~30 seconds)
pio run -t uploadfs      # Upload web files (~10 seconds)
```

### Step 2: Connect Hardware

```
GY-601N1 Module          ESP8266 (D1 Mini)
===============          =================
VCC       ------------>  3.3V
GND       ------------>  GND
SDA       ------------>  D2 (GPIO4)
SCL       ------------>  D1 (GPIO5)
TX        ------------>  D0 (GPIO16)  ← For UART test
RX        ------------>  D4 (GPIO2)   ← For UART test (optional)
```

### Step 3: Open Web Interface

1. **Connect to WiFi:**
   - Network: `GY601-Diagnostic`
   - Password: `diagnose123`

2. **Open browser:**
   - Go to: http://192.168.4.1

3. **Run tests!**

## What You'll See

### Main Interface

```
┌─────────────────────────────────────────────────────┐
│  🔧 GY-601N1 Diagnostic Tool                        │
│  Testing I2C and UART communication                 │
└─────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────┐
│  📡 I2C Bus Scan              [2 Devices] ✅        │
├─────────────────────────────────────────────────────┤
│  [Run I2C Test]                                     │
│                                                     │
│  ✅ IMU (ICM-45686/42688) - 0x68                    │
│     ├─ WHO_AM_I (ICM45686)   0x72  0x00  0xE9  ❌   │
│     ├─ WHO_AM_I (ICM42688)   0x75  0x00  0x47  ❌   │
│     └─ PWR_MGMT0             0x4E  0x00   -         │
│                                                     │
│  ❌ Magnetometer - 0x7E                             │
│     ├─ CHIP_ID               0x0D  0x00   -    ❌   │
│     └─ STATUS                0x06  0x00   -         │
└─────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────┐
│  📟 UART Monitor               [Monitoring] 🟢      │
├─────────────────────────────────────────────────────┤
│  [9600] [115200] [57600] [19200] [38400]           │
│  [Start] [Stop] [Clear]                            │
│                                                     │
│  ┌───────────┬──────────────┬──────────┐           │
│  │ 1,247     │ 23           │ 115200   │           │
│  │ Bytes     │ Packets      │ Baud     │           │
│  └───────────┴──────────────┴──────────┘           │
│                                                     │
│  ┌─────────────────────────────────────────┐       │
│  │ 55 53 A1 2B 34 5C 78 9A BC DE F0        │       │
│  │ [ANGLE] Roll: 12.34° Pitch: 45.67°      │       │
│  │ 55 51 12 34 56 78 9A BC DE F0 01        │       │
│  │ [ACC] X: 0.123g Y: -0.456g Z: 1.012g    │       │
│  └─────────────────────────────────────────┘       │
└─────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────┐
│  🔍 Diagnosis & Recommendations                     │
├─────────────────────────────────────────────────────┤
│  ⚠️ Module-Level I2C Problem Detected               │
│                                                     │
│  Problem: Both IMU and Magnetometer are found,     │
│  but both return all zeros.                        │
│                                                     │
│  Root cause: The GY-601N1 has an onboard GD32E23x  │
│  MCU that intercepts I2C communication.            │
│                                                     │
│  🔧 Solutions:                                      │
│  • Option 1: Test UART output (use monitor above)  │
│  • Option 2: Replace with bare ICM-45686 board     │
│  • Option 3: Hardware bypass (advanced)            │
└─────────────────────────────────────────────────────┘
```

## Using the Interface

### Testing I2C

1. Click **"Run I2C Test"** button
2. Wait 2-3 seconds
3. See results:
   - **Green (✅)** = Device working, returns data
   - **Red (❌)** = Device found but returns zeros
   - Table shows all register reads

### Testing UART

1. **Select baud rate** by clicking buttons (try 9600 or 115200 first)
2. Click **"Start UART Monitor"**
3. Watch the black terminal window:
   - Green text = Detected WitMotion packets
   - White hex = Raw data bytes
4. Statistics update automatically:
   - Bytes received counter
   - WitMotion packets detected
5. **Try different bauds** if no data appears
6. Click **"Stop"** when done

### Reading the Diagnosis

The tool automatically analyzes your results and shows:

**✅ Green box = Good news**
- IMU is working
- Problem is in firmware config, not hardware

**⚠️ Yellow box = Needs attention**
- Common issues identified
- Specific recommendations provided

**❌ Red indicators = Hardware issue**
- Clear explanation of what's wrong
- Multiple solution options

## Common Scenarios

### Scenario 1: I2C Works ✅

```
✅ IMU is Working!

Good news: The IMU chip is responding correctly.
Next step: The SlimeVR firmware should work.
```

**What to do:** Configure the main SlimeVR firmware.

---

### Scenario 2: I2C Fails, UART Works ✅

```
⚠️ I2C blocked by onboard MCU
✅ UART data detected! Roll: 12.34° ...
```

**What to do:** Write a custom UART driver for SlimeVR.

---

### Scenario 3: Both Fail ❌

```
❌ Both IMU and MAG return zeros
❌ No UART data after trying all baud rates
```

**What to do:** Replace module with bare ICM-45686 breakout (~$15).

---

### Scenario 4: No Devices Found ⚠️

```
❌ No I2C devices found
```

**What to check:**
- VCC → 3.3V (not 5V!)
- GND → GND
- SDA → D2 (GPIO4)
- SCL → D1 (GPIO5)
- Module has power

## Advantages Over Serial Monitor

| Feature | Web Interface | Serial Monitor |
|---------|--------------|----------------|
| Visual status | ✅ Color-coded | ❌ Text only |
| Easy to read | ✅ Tables & graphs | ❌ Raw output |
| Mobile friendly | ✅ Works on phone | ❌ Computer needed |
| Auto diagnosis | ✅ Built-in | ❌ Manual interpretation |
| Multiple tests | ✅ Switch easily | ❌ Reupload code |
| Real-time stats | ✅ Live counters | ❌ Scroll through text |

## Tips

1. **Start with I2C test first** - Confirms basic connectivity
2. **Try 115200 baud first** for UART - Most common
3. **Wait 10-20 seconds** after powering on ESP before connecting to WiFi
4. **Use phone** if your computer can't connect to the WiFi AP
5. **Refresh page** if it seems stuck (Ctrl+R or F5)

## Troubleshooting

**Can't connect to WiFi?**
- Wait 20 seconds after power-on
- Check WiFi name: `GY601-Diagnostic`
- Password: `diagnose123`
- Try restarting ESP

**Page shows "Failed to mount filesystem"?**
- Run: `pio run -t uploadfs`
- This uploads the web interface files

**I2C test shows nothing?**
- Check wiring
- Verify 3.3V power
- Make sure module is connected

**UART shows no data?**
- Try all baud rates
- Check TX → D0 connection
- Module may not output UART

## Next Steps

Based on your test results, the diagnosis section will tell you exactly what to do next!

See:
- `NEXT_STEPS.md` - Complete action plan
- `INVESTIGATION_STATUS.md` - Technical background
- `web_diagnostic/README.md` - Technical documentation
