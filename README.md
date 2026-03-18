# 10xembed – Drywall Taping Tool Firmware

STM32F407VGT6 firmware for a drywall taping tool. Modular, non-blocking, FreeRTOS-ready.

## Requirements

- **Toolchain:** GNU Arm Embedded (arm-none-eabi-gcc)
- **Build:** CMake 3.20+, Ninja or Make

## Build

```bash
# With Ninja (if available)
cmake --preset Debug
cmake --build build/Debug

# Or with Make
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/gnu-tools-for-stm32.cmake \
  -DCMAKE_BUILD_TYPE=Debug -G "Unix Makefiles" \
  -DCMSIS_Dcore=Cortex-M4 -DCMSIS_Dfpu=SP_FPU -DCMSIS_Dname=STM32F407VGT6 \
  -DCMSIS_Dvendor="STMicroelectronics:13" -DCMSIS_Ddsp=DSP -DCMSIS_Dtz=NO_TZ \
  -DCMSIS_Dmpu=MPU -DCMSIS_Dmve=NO_MVE -DCMSIS_Dendian=Little-endian \
  -DCMSIS_Dsecure="" -DCMSIS_Tcompiler=GCC
cmake --build build
```

Ensure `arm-none-eabi-gcc` is in your PATH.

## Structure

| Path | Description |
|------|-------------|
| `Inc/platform/` | Register defs, GPIO, I2C, SPI, ADC, Timer |
| `Inc/sensors/` | Sensor driver interfaces |
| `Inc/ecat/` | SOES config (cc.h, ecat_options.h, utypes.h) |
| `Src/platform/` | Platform implementations |
| `Src/sensors/` | HX711, AS5600, VL53L1X, ICM-42688, flow |
| `Src/comm/` | LAN9252, SOES ESC HAL, EtherCAT comm |
| `Src/control/` | FSM, PID, fault handling |
| `Src/actuators/` | TB6612 motor, solenoids, DRV8313 pump |
| `Inc/` | FSM, PID, fault, app_config |

## Implemented

- **System:** `SystemInit` (168 MHz HSE+PLL)
- **Platform:** GPIO, I2C, SPI, ADC, TIM2/TIM6/TIM7, PWM
- **Sensors:** HX711 (load cells), AS5600 (encoder), VL53L1X, ICM-42688, flow sensor
- **Control:** FSM (taping states), PID (speed/force), fault handling
- **Actuators:** TB6612 motor driver, cutter solenoid, proportional pressure regulator (force), DRV8313 pump
- **Comm:** LAN9252 SPI, SOES EtherCAT slave, RxPDO/TxPDO
- **Tasks:** FreeRTOS control, sensor, comm tasks

See `docs/CODEBASE.md` for exhaustive file-by-file documentation.

## Pinout (from app_config.h)

- **I2C1:** PB6 SCL, PB7 SDA (VL53L1X, AS5600, ICM-42688)
- **SPI1:** PA5 SCK, PA6 MISO, PA7 MOSI, PA4 CS (LAN9252)
- **ADC1:** PA0 pressure, PA1 current
- **HX711:** PC3/4, PC5/6, PC7/8 (SCK/DOUT per channel)
- **Motors:** TIM2 PWM (tape), PB0/1/2 (TB6612); PD8–15, PC9 (DRV8313 pump)
- **Pressure:** PB4 (TIM3 PWM) → proportional regulator (SMC ITV2030 etc.)
