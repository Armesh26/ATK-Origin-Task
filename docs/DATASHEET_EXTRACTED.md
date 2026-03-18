# Extracted Datasheet Data

Data extracted from successfully fetched datasheets. Use for driver implementation.

---

## HX711 (Load Cell ADC) ✓ FULLY EXTRACTED

**Source:** SparkFun / Avia Semiconductor

### Pinout
| Pin | Name    | Function |
|-----|---------|----------|
| 11  | PD_SCK  | Power-down + serial clock input |
| 12  | DOUT    | Serial data output |
| 15  | RATE    | 0 = 10 SPS, 1 = 80 SPS |

### Serial Protocol (non-blocking implementation)
- **DOUT high** = conversion not ready
- **DOUT low** = data ready, can clock out
- **25–27 positive PD_SCK pulses** shift out 24 bits, MSB first
- **25 pulses** → next conversion: Ch A, Gain 128
- **26 pulses** → next conversion: Ch B, Gain 32
- **27 pulses** → next conversion: Ch A, Gain 64
- **24-bit 2's complement** output

### Timing (µs)
| Param | Min | Typ | Max |
|-------|-----|-----|-----|
| T1: DOUT fall → PD_SCK rise | 0.1 | - | - |
| T2: PD_SCK rise → DOUT valid | 0.1 | - | - |
| T3: PD_SCK high time | 0.2 | 1 | 50 |
| T4: PD_SCK low time | 0.2 | 1 | - |
| Power-down: PD_SCK high | 60 | - | - |

### Settling Time
- RATE=0: 400 ms
- RATE=1: 50 ms

### Reference C Code (blocking – adapt for timer-based non-blocking)
```c
// Wait for DOUT low, then clock 24 bits MSB first
// 25th pulse selects Ch A Gain 128 for next conversion
```

---

## ACS712 (Current Sensor) ✓ EXTRACTED

**Source:** Allegro Microsystems

### Key Parameters
- **Zero-current output:** VCC/2 (e.g. 2.5 V at 5 V supply)
- **Ratiometric:** Output scales with VCC
- **Sensitivity** (choose by part variant):

| Variant | Range | Sensitivity (mV/A) |
|---------|-------|---------------------|
| 05B     | ±5 A  | 185                 |
| 20A     | ±20 A | 100                 |
| 30A     | ±30 A | 66                  |

### Conversion Formula
```
I (A) = (Vout - VCC/2) / Sensitivity
```
Example (20A variant, 5V): `I = (Vout - 2.5) / 0.1`

### ADC Scaling (3.3V MCU, 12-bit ADC)
- If VCC=5V to sensor, use voltage divider or level shift for 3.3V ADC
- Or use STM32 ADC with 3.3V ref: `Vout = (adc_raw / 4095) * 3.3`

---

## YF-B1 / YF-S201 (Flow Sensor) ✓ PARTIAL

**Source:** Seeed / DigiKey (YF-B1 – similar to YF-S201)

### Key Spec
- **Frequency:** F = 11 × Q (Q = L/min)
- **Flow range:** 1–25 L/min
- **Output:** Digital pulse (Hall effect)

### Conversion
```
flow_L_per_min = pulse_freq_Hz / 11
flow_ml_per_min = flow_L_per_min * 1000
```

**Note:** YF-S201 may have different K factor; verify from YF-S201 datasheet if available.

---

## DP83848 (Ethernet PHY) ✓ REFERENCE OBTAINED

**Source:** TI

- MII/RMII interface to MCU
- 25 MHz clock
- MDC/MDIO for management
- Used with LAN9252 for EtherCAT physical layer

---

## VL53L1X (ToF Distance Sensor) ✓ FULLY EXTRACTED

**Source:** ST datasheet + um2356-vl53l1x-api-user-manual-stmicroelectronics.pdf

### I2C Interface
- **Device address:** 0x52 (7-bit); write=0x52, read=0x53
- **Max speed:** 400 kHz
- **Register format:** 16-bit index (MSB first), 8/16/32-bit reads
- **Auto-increment:** Supported for sequential read/write

### API Flow (UM2356 – non-blocking)
1. **DataInit()** — once after reset
2. **StaticInit()** — load device settings
3. **StartMeasurement()** — start ranging
4. **Poll:** `GetMeasurementDataReady()` or wait for GPIO1 interrupt
5. **GetRangingMeasurementData()** — read result
6. **ClearInterruptAndStartMeasurement()** — mandatory after read

### Timing
- **Timing budget:** 20–1000 ms (e.g. 66 ms)
- **Inter-measurement period:** must be > timing_budget + 4 ms
- **Distance modes:** Short (1.3 m), Medium (3 m), Long (4 m, default)

---

## AS5600 (Magnetic Encoder) ✓ FULLY EXTRACTED

**Source:** ams OSRAM (docs/datasheets)

### I2C Interface
- **Slave address:** 0x36 (7-bit)
- **Max SCL:** 1 MHz (Fast-mode Plus)
- **Resolution:** 12-bit

### Register Map (key registers)
| Addr | Name       | R/W | Description                    |
|------|------------|-----|--------------------------------|
| 0x0C | RAW_ANGLE_H| R   | Raw angle bits 11:8            |
| 0x0D | RAW_ANGLE_L| R   | Raw angle bits 7:0              |
| 0x0E | ANGLE_H    | R   | Scaled angle 11:8              |
| 0x0F | ANGLE_L    | R   | Scaled angle 7:0               |
| 0x1B | MAGNITUDE_H| R   | Field magnitude 11:8           |
| 0x1C | MAGNITUDE_L| R   | Field magnitude 7:0             |
| 0x0B | STATUS     | R   | MD, ML, MH (magnet detect)     |

### Angle Conversion
- 12-bit → 0–4095 maps to 0–360°
- `angle_deg = (raw * 360.0f) / 4096.0f`

### Special: ANGLE/RAW_ANGLE/MAGNITUDE
- No auto-increment on read; re-read same register without reloading address pointer if index set to high byte.

---

## ICM-42688 (6-Axis IMU) ✓ FULLY EXTRACTED

**Source:** ds-000439-icm-42688-v-v11.pdf (docs/datasheets)

### I2C/SPI Interface
- **I2C address:** 0x68 (AP_AD0=L) or 0x69 (AP_AD0=H) — 7-bit b110100X
- **SPI:** 4-wire or 3-wire, up to 24 MHz, MSB first
- **Banked registers:** REG_BANK_SEL at Bank 0, 0x76, bits 7:4

### Key Registers (Bank 0)
| Addr | Name           | Description                    |
|------|----------------|--------------------------------|
| 0x75 | WHO_AM_I       | Device ID                      |
| 0x76 | REG_BANK_SEL   | Bank select (bits 7:4)         |
| 0x1D-0x1E | TEMP_DATA1/0 | Temperature 16-bit             |
| 0x1F-0x24 | ACCEL_DATA_X/Y/Z1/0 | Accel 16-bit per axis  |
| 0x25-0x2A | GYRO_DATA_X/Y/Z1/0  | Gyro 16-bit per axis   |
| 0x4E | PWR_MGMT0      | GYRO_MODE, ACCEL_MODE          |
| 0x4F | GYRO_CONFIG0   | GYRO_FS_SEL, GYRO_ODR          |
| 0x50 | ACCEL_CONFIG0  | ACCEL_FS_SEL, ACCEL_ODR        |

### Scale Factors (16-bit)
- **Accel FSR:** ±2g, ±4g, ±8g, ±16g → LSB/g varies
- **Gyro FSR:** ±15.6 to ±2000 dps → LSB/dps varies
- **Temp:** °C = (TEMP_DATA/132.48) + 25

### Power Modes (PWR_MGMT0)
- ACCEL_MODE=1: Low Noise; =2: Low Power
- GYRO_MODE=1: Low Noise

---

## MPX5010 (Pressure Sensor) ✓ FULLY EXTRACTED

**Source:** NXP (docs/datasheets)

### Transfer Function
```
Vout = VS × (0.09 × P + 0.04) ± 5% VFSS
```
With VS = 5 V: `Vout = 0.45×P + 0.2`

### Inverse (P from Vout)
```
P_kPa = (Vout/VS - 0.04) / 0.09
```
With VS=5V: `P_kPa = (Vout - 0.2) / 0.45`

### Key Specs
- **Pressure range:** 0–10 kPa (0–1019 mm H₂O)
- **Sensitivity:** 450 mV/kPa typ
- **Voff (0 kPa):** 0–0.425 V
- **VFSO (10 kPa):** 4.475–4.925 V

---

## DRV8313 (BLDC Motor Driver) ✓ EXTRACTED

**Source:** TI (docs/datasheets/drv8313.pdf)

### Pin Functions (28-pin PWP / 36-pin RHH)
| Pin | Name   | Type | Description |
|-----|--------|------|--------------|
| 26/1 | EN1   | I    | Channel enable; H=enable, internal pulldown |
| 24/35 | EN2  | I    | Channel enable |
| 22/33 | EN3  | I    | Channel enable |
| 27/2 | IN1   | I    | Channel input; H=high-side, L=low-side; no effect when EN=0 |
| 25/36 | IN2  | I    | Channel input |
| 23/34 | IN3  | I    | Channel input |
| 17/27 | nSLEEP | I | H=active, L=sleep; internal pulldown |
| 16/26 | nRESET | I | Active-low reset; clears faults, disables outputs |
| 18/28 | nFAULT | OD | Fault output; L=fault, open-drain, needs pullup |

### Control Logic (per phase)
| ENx | INx | OUTx |
|-----|-----|------|
| 0   | -   | Hi-Z |
| 1   | 1   | High (to VM) |
| 1   | 0   | Low (to GND) |

### 6-Step Commutation (CW)
| Step | Phase A | Phase B | Phase C | EN1 | EN2 | EN3 | IN1 | IN2 | IN3 |
|------|---------|---------|--------|-----|-----|-----|-----|-----|-----|
| 0 | + | - | off | 1 | 1 | 0 | 1 | 0 | 0 |
| 1 | + | off | - | 1 | 0 | 1 | 1 | 0 | 0 |
| 2 | off | + | - | 0 | 1 | 1 | 0 | 1 | 0 |
| 3 | - | + | off | 1 | 1 | 0 | 0 | 1 | 0 |
| 4 | - | off | + | 1 | 0 | 1 | 0 | 0 | 1 |
| 5 | off | - | + | 0 | 1 | 1 | 0 | 0 | 1 |

### Specs
- **VM:** 8–60 V
- **Peak current:** 2.5 A per channel
- **PWM freq (ENx, INx):** 0–250 kHz
- **VIL/VIH:** 0.6 V / 2.2 V (3.3 V logic compatible)

---

## TB6612FNG (DC Motor Driver) ✓ EXTRACTED

**Source:** Toshiba (docs/datasheets)

### Pin Functions (Channel A – tape motor)
| Pin   | Name  | Function                    |
|-------|-------|-----------------------------|
| 21    | AIN1  | Direction input 1          |
| 22    | AIN2  | Direction input 2          |
| 23    | PWMA  | PWM input                  |
| 19    | STBY  | Standby: L=standby, H=active|

### Control Truth Table
| IN1 | IN2 | PWM | STBY | Mode        |
|-----|-----|-----|------|-------------|
| H   | L   | H   | H    | CW          |
| L   | H   | H   | H    | CCW         |
| H   | H   | -   | H    | Short brake |
| L   | L   | H   | H    | Stop (Hi-Z) |

### Specs
- **PWM freq:** up to 100 kHz
- **STBY:** Pull low for standby; 200 kΩ internal pull-down

---

## EE-SX673 (Tape Presence Sensor) ✓ EXTRACTED

**Source:** Omron (docs/datasheets)

- **Type:** Through-beam, slot 5 mm
- **Output:** NPN open collector
- **Logic:** Dark-ON / Light-ON selectable
- **Supply:** 5–24 VDC
- **Sensing:** Tape in slot → beam blocked → output changes (depends on Light-ON vs Dark-ON)

**Interface:** Digital GPIO with pull-up; read high/low for tape present/absent.

---

## LAN9252 (EtherCAT) ✓ FULLY EXTRACTED

**Source:** `LAN9252-Data-Sheet-DS00001909.pdf` in docs/datasheets

### SPI Pins (SPI with GPIO/MII mode)
| Pin | SPI Name | Function |
|-----|----------|----------|
| D5  | SCS#     | Chip select (active low) |
| D9  | SCK      | Serial clock |
| D0  | SI/SIO0  | Serial data in |
| D1  | SO/SIO1  | Serial data out |

### SPI Protocol
- **Clock:** Sample on rising edge, output on falling edge. Up to 80 MHz (30 MHz for READ).
- **Sequence:** Instruction (8b) → Address (2 bytes) → [Dummy 1 byte for FASTREAD] → Data (32-bit DWORDs)
- **Address:** 14-bit byte address. Bits [15:14]: 01b=auto-increment, 10b=auto-decrement for multi-read
- **Data:** Little endian, LSB first

### SPI Instructions
| Cmd      | Code | Addr | Dummy | Max Freq |
|----------|------|------|-------|----------|
| READ     | 0x03 | 2    | 0     | 30 MHz   |
| FASTREAD | 0x0B | 2    | 1     | 80 MHz   |
| WRITE    | 0x02 | 2    | 0     | 80 MHz   |

### Init Sequence
1. Poll **BYTE_TEST** until correct pattern (0x87654321)
2. Poll **HW_CFG** READY bit until set
3. Wake from D1/D2/D3: Read BYTE_TEST to wake, then poll READY

### Key Registers (byte offset)
- **BYTE_TEST:** Init/wake polling
- **HW_CFG:** READY bit (bit 0), Device Ready
- **PMT_CTRL** (084h): READY, power management
- **HBI Indexed mode:** HBI_IDX_0 (00h), HBI_DATA_0 (04h), etc. — write index, then read/write data

### EtherCAT
- 4K bytes DPRAM
- 3 FMMUs, 4 SyncManagers
- Use Beckhoff SSC for protocol; LAN9252 provides ESC (EtherCAT Slave Controller) + PHYs

---

## Beckhoff SSC (EtherCAT Slave Stack)

As noted by the user: for EtherCAT with LAN9252, consider **Beckhoff SSC (Slave Stack Code)** for protocol handling. This is typically licensed/integrated separately from the hardware drivers.
