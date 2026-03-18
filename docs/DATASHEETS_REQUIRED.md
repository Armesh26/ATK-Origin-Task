# Required Datasheets & Reference Documents

**Status:** See `DATASHEET_EXTRACTED.md` for data already extracted (HX711, ACS712, YF flow sensor).

For correct implementation and pin/register configuration, obtain these documents:

## MCU & Core
| Document | Purpose |
|----------|---------|
| **STM32F407xx Reference Manual** (RM0090) | DMA mapping, timer channels, ADC channels, alternate functions |
| **STM32F407xx Datasheet** | Pinout, electrical characteristics |
| **STM32F4xx HAL User Manual** | HAL API usage, callback patterns |

## Sensors
| Component | Document | Key Info Needed |
|-----------|----------|-----------------|
| **VL53L1X** | ST VL53L1X Datasheet / API Manual | I2C addr (0x29), measurement sequence, non-blocking polling |
| **AS5600** | AMS AS5600 Datasheet | I2C addr (0x36), angle registers, resolution |
| **ICM-42688** | TDK ICM-42688 Datasheet | SPI mode, register map, FIFO/DMA options |
| **HX711** | Avia HX711 Datasheet | Serial protocol (clock/data), gain, conversion time |
| **MPX5010** | NXP MPX5010 Datasheet | Transfer function (V vs kPa), ADC scaling |
| **ACS712** | Allegro ACS712 Datasheet | Sensitivity (mV/A), zero-current output |
| **TCRT5000** | Vishay TCRT5000 | Digital output logic |
| **YF-S201** | Flow sensor | Pulse frequency vs flow rate (L/min) |

## Actuators & Drivers
| Component | Document | Key Info |
|-----------|----------|----------|
| **TB6612FNG** | Toshiba TB6612 Datasheet | PWM frequency, standby, direction pins |
| **DRV8313** | TI DRV8313 Datasheet | Hall inputs, PWM requirements for BLDC |
| **LAN9252** | Microchip LAN9252 Datasheet | SPI interface, EtherCAT register map |

## RTOS
| Document | Purpose |
|----------|---------|
| **FreeRTOS Reference Manual** | Task priorities, queue/semaphore API |
| **CMSIS-RTOS v2** | API for FreeRTOS wrapper |
