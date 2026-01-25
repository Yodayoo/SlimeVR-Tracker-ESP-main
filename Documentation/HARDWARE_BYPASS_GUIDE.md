# GY-601N1 Hardware Bypass Guide

## The NRST Hack - Disabling the GD32 MCU

**Good news!** Instead of soldering to the tiny ICM-45686 chip, we can simply
**hold the GD32 MCU in reset** by grounding its NRST pin. This is MUCH easier!

When the GD32 is held in reset:
- All GPIO pins go to High-Z (high impedance / floating)
- The MCU effectively disconnects from the I2C bus
- The ICM-45686 and QMC6309 become directly accessible

---

## Quick Reference

| Before Bypass | After Bypass |
|---------------|--------------|
| 0x68 = GD32 (fake) | 0x68 = ICM-45686 (real) |
| 0x7E = GD32 bootloader | 0x7E = Gone |
| WHO_AM_I = 0x00 | WHO_AM_I = 0xE9 or 0x47 |
| 0x0D = Hidden | 0x0D = QMC6309 magnetometer |

---

## Board Layout (Front View)

```
    [VCC] [GND] [SCL] [SDA] [SA0] [CS] [INT1] [INT2]
      o     o     o     o     o    o     o      o
      |     |     |     |     |    |     |      |
    +------------------------------------------------+
    |  [passive]    [passive]    [passive]           |
    |     components    components                   |
    |                                                |
    |        +----------------+     +--------+       |
    |        |                |     |        |       |
    |        |   GD32E23x     |     |  MAG   |       |
    |        |     MCU        |     | QMC58xx|       |
    |        |  (BLOCKING)    |     |        |       |
    |        +----------------+     +--------+       |
    |                                                |
    |    +------------+                              |
    |    | ICM-45686  |   <-- TARGET CHIP            |
    |    |   (IMU)    |                              |
    |    +------------+                              |
    |                                                |
    +------------------------------------------------+
```

**Chips on board:**
1. **GD32E23x** (center) - The MCU blocking I2C access - BYPASS THIS
2. **ICM-45686** (likely bottom left area) - The actual IMU we want
3. **Magnetometer** (right side, "AN CJa") - QMC5883L or similar

---

## ICM-45686 Pinout (14-pin LGA, 2.5x3mm)

```
        +---+---+---+---+
        | 8 | 9 |10 |11 |     8=VDD, 9=GND, 10=RESV, 11=CS
        +---+---+---+---+
    7 --|               |-- 12  (12=SCL) <-- NEED THIS
        |   ICM-45686   |
    6 --|               |-- 13  (13=SDA) <-- NEED THIS
        +---+---+---+---+
        | 5 | 4 | 3 | 2 |     5=VDDIO, 4=INT1, 3=RESV, 2=RESV
        +---+---+---+---+
              | 1 |           1=AD0 (address select)
              +---+
             (14=FSYNC underneath)
```

**Critical pins for I2C bypass:**
- Pin 12: SCL (I2C Clock)
- Pin 13: SDA (I2C Data)
- Pin 11: CS (must be HIGH for I2C mode)
- Pin 1: AD0 (GND=0x68, VDD=0x69)

---

## NRST Bypass Procedure (Recommended)

### Tools Required
- Soldering iron with fine tip
- 30-32 AWG wire (magnet wire ideal)
- Magnifying glass or loupe
- Multimeter
- Steady hands

### Step 1: Identify the GD32E230 Chip

Look at the front of the module for the larger chip (TSSOP-20 package).
It should be marked "GD E230F8" or similar GigaDevice marking.

```
    TSSOP-20 Package - Top View

    Pin 1 dot/notch
        ↓
    +---u---+
  1 |●      | 20
  2 |       | 19
  3 |       | 18
  4 | NRST  | 17    ← Pin 4 is NRST (Reset)
  5 |       | 16
  6 |       | 15
  7 |       | 14
  8 |       | 13
  9 |       | 12
 10 |       | 11
    +-------+
```

### Step 2: Solder NRST (Pin 4) to GND

This is the key step! Just one wire:
- From: GD32 Pin 4 (NRST)
- To: Any GND point on the board

**What this does:**
- Holds the MCU in permanent reset state
- All MCU GPIO pins become High-Z (floating)
- MCU releases control of the I2C bus
- Sensors become directly accessible!

### Step 3: Verify the Bypass

Power on and check current draw:
- Before: ~15-20mA (MCU running)
- After: ~3-5mA (MCU in reset, only sensors active)

Run I2C scan:
- Should see: 0x68 (ICM-45686) and 0x0D (QMC6309)
- Should NOT see: 0x7E (GD32 disabled)

### Step 4: Check Bus Topology

Use multimeter continuity mode:

**Test:** Check resistance between External Header SDA and sensor-side of pull-up resistor

| Result | Meaning | Action |
|--------|---------|--------|
| < 1Ω | Traces are parallel | Done! Bypass complete! |
| Open/Infinite | Split bus design | Need fly wires (see below) |

---

## If Split Bus: Fly Wire Procedure

Only needed if Step 4 shows open circuit (split bus design).

### Solder Fly Wires

Connect external header directly to sensor-side of I2C pull-ups:

```
External Header          Sensor-Side Pull-Ups
     SDA  ─────────────→  SDA pull-up (near ICM-45686)
     SCL  ─────────────→  SCL pull-up (near ICM-45686)
```

**Tips:**
- Keep wires under 30mm to minimize parasitic capacitance
- Use thin magnet wire (30-32 AWG)
- Route away from power traces

---

## Alternative: Original Direct Bypass (Advanced)

If NRST hack doesn't work, you can try direct connection to ICM-45686.
This requires microscope and professional SMD skills.

### ICM-45686 Pinout (14-pin LGA, 2.5x3mm - pads underneath!)

| ICM-45686 Pin | Connect To | ESP8266 Pin |
|---------------|------------|-------------|
| Pin 12 (SCL)  | SCL        | D1 (GPIO5)  |
| Pin 13 (SDA)  | SDA        | D2 (GPIO4)  |
| Pin 11 (CS)   | VCC (3.3V) | 3.3V        |
| Pin 8 (VDD)   | VCC        | 3.3V        |
| Pin 5 (VDDIO) | VCC        | 3.3V        |
| Pin 9 (GND)   | GND        | GND         |
| Pin 1 (AD0)   | GND        | GND (addr 0x68) |

Add 4.7k pull-up resistors on SCL and SDA to 3.3V.

---

## Alternative: Find Test Points

Instead of soldering to the tiny LGA pads, look for:
1. **Vias** - Small holes in the PCB that connect to traces
2. **Test points** - Exposed pads for factory testing
3. **Component pads** - Resistors/capacitors in the I2C path

These are much easier to solder to than the chip itself.

---

## Testing After Bypass

1. Power on and check for shorts (no smoke!)
2. Run I2C scan - should see 0x68 (ICM-45686 directly)
3. Read WHO_AM_I register 0x72 - should return 0xE9
4. If successful, the bypass worked!

---

## Risks Assessment

### NRST Hack (Recommended Method)
| Risk | Likelihood | Consequence |
|------|------------|-------------|
| Bridge adjacent pins | Low | May damage MCU |
| Cold solder joint | Low | Intermittent reset |
| Wrong pin | Low | No effect or damage |

**Success probability: ~70-80%** - Much easier than direct bypass!

### Direct ICM-45686 Bypass (Advanced)
| Risk | Likelihood | Consequence |
|------|------------|-------------|
| Destroy ICM-45686 | Medium | Module unusable |
| Lift pads | High | Module unusable |
| Bridge pins | High | Erratic behavior |

**Success probability: ~20-30%** - Requires professional skills

---

## Firmware Configuration After Bypass

Once bypass is successful, configure SlimeVR firmware:

### defines.h
```cpp
// IMU Configuration
#define IMU IMU_ICM45686

// I2C Addresses (after bypass)
#define PRIMARY_IMU_ADDRESS_ONE 0x68

// Pin Mapping (D1 Mini)
#define PIN_IMU_SDA D2  // GPIO4
#define PIN_IMU_SCL D1  // GPIO5

// Magnetometer (now visible!)
#define MAGNETOMETER MAG_QMC6309
#define MAG_ADDRESS 0x0D
```

### Clock Source Fix

**Important:** The ICM-45686 may have been using the GD32 as its clock source.
After bypass, you may need to force internal RC oscillator.

In the ICM45686 driver initialization, ensure:
```cpp
// Register INTF_CONFIG1 (0x4D)
// Bits 1:0 = CLK_SEL
// Set to 0x00 for Internal RC Oscillator
writeRegister(0x4D, 0x00);
```

If WHO_AM_I reads correctly but sensor data is stuck, this is likely the issue.

---

## Verification Checklist

After bypass, verify:

- [ ] I2C scan shows 0x68 (ICM-45686)
- [ ] I2C scan shows 0x0D (QMC6309 magnetometer)
- [ ] I2C scan does NOT show 0x7E (GD32 disabled)
- [ ] WHO_AM_I (reg 0x75) returns 0xE9 or 0x47 (not 0x00)
- [ ] Accelerometer Z reads ~1.0g when flat
- [ ] Gyroscope reads ~0 when stationary

---

## Summary: NRST Hack vs Buy New

| Option | Cost | Time | Risk | Success Rate |
|--------|------|------|------|--------------|
| NRST Hack | $0 | 30 min | Low | ~70-80% |
| Direct Bypass | $0 | 2+ hrs | High | ~20-30% |
| Buy BMI270/ICM-42688 | $8-15 | Days (shipping) | None | 100% |

The NRST hack is worth trying first - it's just one wire!

Good luck!
