# 10xembed Codebase Reference

Exhaustive documentation of every source file, its functions, and purpose.

---

## Application Layer

### `Src/main.c`
**Purpose:** Bootstrap entry point.

| Function | Description |
|----------|-------------|
| `main()` | Calls `app_init()` with static `app_ctx`, then `app_run()`. Never returns (scheduler runs). |

---

### `Src/app/app.c`
**Purpose:** Application initialization and FreeRTOS task creation.

| Function | Description |
|----------|-------------|
| `platform_init()` | Enables GPIO clocks for ports A, B, C. |
| `sensors_init(ctx)` | Initializes I2C, AS5600, HX711, VL53L1X, ICM42688, ADC, flow sensor, digital sensors. |
| `actuators_init()` | Initializes TB6612 motor driver and solenoids. |
| `app_init(ctx)` | Zeroes context, runs platform/sensor/actuator init, FSM init, fault init, comm init; creates fault mutex; configures and initializes PID (speed + force). |
| `app_run(ctx)` | Creates control (prio 2), sensor (prio 1), comm (prio 1) tasks; starts scheduler. |

---

### `Src/app/control_task.c`
**Purpose:** Control task – fault evaluation, FSM tick, actuator outputs. Runs at 1 ms (CONTROL_LOOP_PERIOD_MS).

| Function | Description |
|----------|-------------|
| `app_control_task(pv)` | Main loop: sets health_control; feeds IWDG only when health_control && health_sensor && health_comm; copies fault_inputs; runs `fault_evaluate()` (E10→FAULT on comm loss); injects faults into FSM; gets command (CMD_NONE when comm lost); runs `fsm_tick()`; drives actuators. |

**Actuator logic by state (cascaded control, proportional pressure):**
- **FAULT:** Standby, cutter off, pressure zero, pump disable.
- **END:** Cut phase → cutter on, pump off; cleaning → applicator on, motor CW 30%, pump cascaded (flow→current→duty); retract → motor CCW 40%, pump off.
- **PRIMING:** Motor stop, applicator on, pump cascaded (flow→current→duty).
- **ENGAGE:** Motor stop, applicator from force PID. Reach FORCE_TARGET_N; Button7=1 when reached (notify robot).
- **TAPING:** Tape motor cascaded; pump cascaded; force via proportional pressure (PID output → set_pressure).
- **ENGAGE:** Motor stop, pressure via force PID, pump flow PID.
- **Other (READY, HOLD, BOOT):** Motor stop, cutter off, pressure ramp to zero, pump disable.

---

### `Src/app/sensor_task.c`
**Purpose:** Sensor polling and fault_inputs update. Runs at 10 ms (SENSOR_POLL_PERIOD_MS).

| Function | Description |
|----------|-------------|
| `app_sensor_task(pv)` | Polls AS5600 (speed), HX711 (force, container, tension), VL53L1X (distance), ICM42688, ADC (pressure, current), flow sensor, digital sensors (tape presence, e-stop); builds `fault_inputs_t`; copies to `ctx->fault_inputs` under mutex. |

---

### `Src/app/comm_task.c`
**Purpose:** EtherCAT communication cycle.

| Function | Description |
|----------|-------------|
| `app_comm_task(pv)` | Calls `comm_cycle()` every COMM_CYCLE_PERIOD_MS (1 ms). |

---

### `Inc/app/app.h`
**Purpose:** Application context and API.

| Type / API | Description |
|------------|-------------|
| `app_ctx_t` | Holds tick_ms, sensor contexts (AS5600, HX711, VL53L1X, ICM42688), FSM, fault, fault_inputs, fault_status, fault_mutex, PID contexts. |
| `app_init(ctx)` | Initialize application. |
| `app_run(ctx)` | Create tasks and start scheduler. |

---

## Configuration

### `Inc/app_config.h`
**Purpose:** Pin assignments, timing, thresholds, setpoints.

| Section | Contents |
|---------|----------|
| Timing | CONTROL_LOOP_PERIOD_MS (1), SENSOR_POLL_PERIOD_MS (10), COMM_CYCLE_PERIOD_MS (1). |
| I2C | Instance, SCL/SDA pins, speed, device addresses. |
| SPI | LAN9252 pins (SCK, MISO, MOSI, CS, IRQ). |
| ADC | Channels (pressure, current), DMA, oversample count. |
| Digital GPIO | Tape presence, flow sensor, e-stop pins. |
| HX711 | Per-channel SCK/DOUT pins. |
| PWM/Motor | TB6612 IN1/IN2/STBY pins. |
| Solenoids | Cutter, applicator pins. |
| Setpoints | Force, speed, flow, tension targets. |
| Fault thresholds | Current, pressure, compound empty, contact loss, jam, flow timeout, comm timeout. |
| Safety | FORCE_PARAM_MIN/MAX_N, SPEED_PARAM_MIN/MAX_RPM (RxPDO bounds), IWDG_TIMEOUT_MS (80 ms), multi-task health (feed only when control+sensor+comm all healthy). |
| END phase durations | END_CUT_MS, END_CLEANING_MS, END_RETRACT_MS. |

---

## Control Layer

### `Src/control/fsm.c`
**Purpose:** Hierarchical state machine for taping tool.

| Function | Description |
|----------|-------------|
| `fsm_init_transitions()` | Fills transition table: BOOT→READY, READY→PRIMING/ENGAGE, PRIMING→ENGAGE, ENGAGE→TAPING, TAPING→END (STOP/CUT) or HOLD (PAUSE), END→READY (RETRACT), HOLD→TAPING (RESUME), FAULT→READY (RESET_FAULT). |
| `fsm_init(ctx)` | Clears context, sets state to BOOT. |
| `fsm_tick(ctx, cmd, tick_ms, tape_present)` | Forces FAULT on any fault flags; handles CMD_RESET_FAULT in FAULT; applies transitions; advances END sub-phases (CUT→CLEANING→RETRACT) by duration; retries cut on tape present, faults E08 after retry. |
| `fsm_fault(ctx, flags)` | ORs fault_flags into context. |
| `fsm_get_state(ctx)` | Returns current state. |
| `fsm_get_substate(ctx, taping, end)` | Returns taping_sub and/or end_sub. |
| `fsm_cmd_valid(ctx, cmd)` | True if transition exists for current state and cmd. |

---

### `Inc/fsm.h`
**Purpose:** FSM types and API.

| Type | Description |
|------|-------------|
| `fsm_state_t` | BOOT, READY, PRIMING, ENGAGE, TAPING, END, HOLD, FAULT. |
| `fsm_taping_substate_t` | NORMAL, CORNER. |
| `fsm_end_substate_t` | CUT, CLEANING, RETRACT. |
| `fsm_cmd_t` | CMD_NONE, ENGAGE, START_PRIMING, START_TAPING, STOP_TAPING, CUT_TAPE, CLEAN, RETRACT, PAUSE, RESUME, RESET_FAULT, etc. |
| `fsm_ctx_t` | state, taping_sub, end_sub, fault_flags, end_phase_t0_ms, cut_retry_count. |

---

### `Src/control/pid.c`
**Purpose:** Discrete PID with anti-windup.

| Function | Description |
|----------|-------------|
| `pid_init(ctx, params)` | Copies params, zeroes integral and prev values. |
| `pid_reset(ctx)` | Zeroes integral, prev_error, prev_measurement. |
| `pid_compute(ctx, setpoint, measurement)` | Computes error, updates integral (clamped), derivative (on error or measurement), returns saturated output. |
| `pid_set_limits(ctx, out_min, out_max)` | Updates output limits. |

---

### `Inc/pid.h`
**Purpose:** PID types and API.

| Type | Description |
|------|-------------|
| `pid_params_t` | kp, ki, kd, dt, out_min, out_max, integral_max. |
| `pid_ctx_t` | params, integral, prev_error, prev_measurement, derivative_on_measurement. |

---

### `Src/control/fault.c`
**Purpose:** Fault evaluation and priority ordering.

| Function | Description |
|----------|-------------|
| `fault_init(ctx)` | Zeroes context. |
| `fault_evaluate(ctx, inputs, status, tick_ms)` | Evaluates E01–E11 (critical) and E20–E29 (sensor) faults, W01–W05 warnings; updates status; builds priority-ordered fault list. Returns true if critical fault. |
| `fault_clear(ctx)` | Clears prev_faults and timeout state. |
| `fault_build_list(flags, warnings, list, count)` | Fills list with fault indices in priority order. |

**Fault conditions (examples):** E11 e-stop, E10 comm loss, E01 tape break, E07 overcurrent, E06 low pressure, E02 jam, E03 compound empty, E05 contact loss, E04 no flow, E09 sync error, E08 cutter failure, E20–E29 sensor failures.

---

### `Inc/fault.h`
**Purpose:** Fault codes, types, API.

| Defines | FAULT_E01–E11, E20–E29, WARN_W01–W05. |
| Types | `fault_ctx_t`, `fault_status_t`, `fault_inputs_t`. |

---

## Actuators

### `Src/actuators/tb6612.c`
**Purpose:** TB6612FNG DC motor driver for tape motor.

| Function | Description |
|----------|-------------|
| `tb6612_init()` | Enables GPIO B, configures IN1/IN2/STBY; starts PWM (20 kHz); STBY low at init (safe default on reset). |
| `tb6612_set_drive(dir, duty)` | Sets IN1/IN2 for CW/CCW/STOP; sets PWM duty 0–100%. |
| `tb6612_standby(standby)` | STBY low = standby, high = active. |

---

### `Inc/actuators/tb6612.h`
**Purpose:** TB6612 API.

| Type | `tb6612_dir_t` (CW, CCW, STOP). |

---

### `Src/actuators/solenoids.c`
**Purpose:** Cutter solenoid (binary). Applicator replaced by proportional pressure regulator.

| Function | Description |
|----------|-------------|
| `solenoids_init()` | Configures PB10 (cutter) as output, low. |
| `solenoid_cutter(on)` | Sets cutter GPIO. |

---

### `Inc/actuators/solenoids.h`
**Purpose:** Cutter solenoid API (binary). Force control uses proportional pressure regulator.

---

### `Src/actuators/pressure_output.c`
**Purpose:** Proportional pressure regulator (e.g. SMC ITV2030) for continuous force control.

| Function | Description |
|----------|-------------|
| `pressure_output_init()` | Initializes PWM (TIM3 CH1 PB4) for analog output. |
| `set_pressure(normalized)` | Sets pressure 0–1; clamped, rate-limited. |
| `pressure_output_disable()` | Immediately sets pressure to zero (FAULT). |

---

### `Inc/actuators/pressure_output.h`
**Purpose:** Pressure regulator API.

---

### `Src/actuators/drv8313.c`
**Purpose:** DRV8313 BLDC motor driver for compound pump.

| Function | Description |
|----------|-------------|
| `drv8313_init()` | Configures GPIO (IN1/2/3, EN1/2/3, nSLEEP, nRESET, nFAULT); nSLEEP low at init (safe default). |
| `drv8313_set_speed(duty)` | Sets pump speed 0–100%; open-loop 6-step commutation. |
| `drv8313_tick(tick_ms)` | Advances 6-step; call every 1 ms from control task. |
| `drv8313_disable()` | nSLEEP low, all phases off. |
| `drv8313_fault()` | True if nFAULT low. |

---

### `Inc/actuators/drv8313.h`
**Purpose:** DRV8313 API.

---

## Communication (EtherCAT)

### `Src/comm/ecat_comm.c`
**Purpose:** EtherCAT/comm layer – SOES integration, structured PDO mapping.

| Symbol/Function | Description |
|------------------|-------------|
| `Obj` | Global `_Objects` for SOES object dictionary. |
| `cb_set_outputs()` | SOES callback: maps Obj.RxPDO (Command, Seq, params) → fsm_cmd_t. Sequencing: only process when Seq changed. |
| `cb_get_inputs()` | SOES callback: writes State, CmdAck, SeqAck, FaultFlags, StatusFlags to Obj.TxPDO. |
| `comm_init()` | Zeroes state; calls lan9252_init(); configures EXTI8 (PA8) for LAN9252 IRQ; calls ecat_slv_init() if LAN9252 OK. |
| `EXTI9_5_IRQHandler()` | Clears EXTI8, sets lan9252_irq_pending. |
| `comm_lan9252_irq_pending()` | Returns and clears IRQ flag. |
| `comm_cycle()` | Updates tick; if LAN9252 OK, clears IRQ, runs ecat_slv(), updates heartbeat. |
| `comm_get_ok(now_ms)` | True if LAN9252 OK and heartbeat within COMM_TIMEOUT_MS. |
| `comm_get_cmd()` | Returns current_cmd. |
| `comm_set_status(state, fault_flags, force_reached)` | Stores state, fault_flags, force_reached for cb_get_inputs. |
| `comm_safeoutput()` | SOES callback: zero command, drive actuators to safe (motor standby, solenoids off, pump disable). |
| `comm_get_force_target_n()` | Force target from RxPDO (N). 0 = use config. Rejected if &lt; MIN or &gt; MAX; sets PARAM_ERROR. |
| `comm_get_speed_target_rpm()` | Speed target from RxPDO (RPM). 0 = use config. Rejected if &lt; MIN or &gt; MAX; sets PARAM_ERROR. |
| `comm_get_flow_target_ml_min()` | Flow target from RxPDO (ml/min). 0 = use config. Rejected if &lt; MIN or &gt; MAX; sets PARAM_ERROR. |
| `comm_get_corner_signal()` | RxPDO Flags bit0. |
| `comm_tick(t)` | No-op (tick from xTaskGetTickCount in comm_cycle). |

---

### `Inc/comm/ecat_comm.h`
**Purpose:** Comm API declarations.

---

### `Src/comm/lan9252.c`
**Purpose:** LAN9252 SPI driver – 32-bit read/write at 30 MHz.

| Function | Description |
|----------|-------------|
| `lan9252_cs(assert)` | Asserts/deasserts CS (PA4). |
| `lan9252_init()` | Configures CS, SPI1 @ 30 MHz; polls BYTE_TEST then HW_CFG READY. |
| `lan9252_read_reg(addr)` | 7-byte SPI: READ cmd + addr + 4 data bytes. |
| `lan9252_write_reg(addr, val)` | 7-byte SPI: WRITE cmd + addr + 4 data bytes. |
| `lan9252_read(addr, buf, len)` | Reads in 4-byte chunks via read_reg. |
| `lan9252_write(addr, buf, len)` | Writes in 4-byte chunks via write_reg. |

---

### `Inc/comm/lan9252.h`
**Purpose:** LAN9252 API and register defines (BYTE_TEST, HW_CFG, READY_BIT).

---

### `Src/comm/esc_hw.c`
**Purpose:** SOES ESC hardware abstraction for LAN9252 on STM32.

| Function | Description |
|----------|-------------|
| `ESC_read_csr()` | Reads CSR via 0x300/0x304 indirect registers. |
| `ESC_write_csr()` | Writes CSR. |
| `ESC_read_pram()` | Reads PRAM via read FIFO at 0x000. |
| `ESC_write_pram()` | Writes PRAM via write FIFO at 0x020. |
| `ESC_read(addr, buf, len)` | CSR for addr < 0x1000, PRAM otherwise. |
| `ESC_write(addr, buf, len)` | Same routing. |
| `ESC_reset()` | No-op. |
| `ESC_init(config)` | No-op (LAN9252 init done earlier). |

---

### `Src/comm/slave_objectlist.c`
**Purpose:** SOES object dictionary – RxPDO (0x1600), TxPDO (0x1A00).

| Objects | 1000 (Device Type), 1008 (Name "10xembed"), 1009/100A (HW/SW rev), 1018 (Identity), 1600 (RxPDO mapping), 1A00 (TxPDO mapping), 1C00/1C12/1C13 (SM config), 6000 (TxPDO data), 7000 (RxPDO data), 8000 (Parameters). |
| `SDOobjects[]` | Object list for SOES. |

---

## EtherCAT Config (Inc/ecat/)

### `Inc/ecat/cc.h`
**Purpose:** Compiler/platform macros for SOES.

| Defines | MIN, MAX, CC_PACKED, CC_ALIGNED, CC_ASSERT, CC_SWAP16/32, CC_ATOMIC_*, htoes/htoel/etohs/etohl, EC_LITTLE_ENDIAN, DPRINT (no-op). |

---

### `Inc/ecat/ecat_options.h`
**Purpose:** SOES build options.

| Defines | USE_FOE=0, USE_EOE=0; mailbox sizes; SM2/SM3 addresses and config; MAX_RXPDO_SIZE, MAX_TXPDO_SIZE. |

---

### `Inc/ecat/utypes.h`
**Purpose:** SOES object storage.

| Type | `_Objects` with serial, TxPDO (State, CmdAck, SeqAck, FaultFlags, StatusFlags), RxPDO (Command, Seq, ForceParam, SpeedParam, FlowParam, Flags), Parameters. |
| `Obj` | extern instance. |
| CMD_CODE_* | Command codes (0=none, 1=engage, 2=start_priming, …). |
| RX_FLAG_CORNER, TX_FLAG_* | RxPDO/TxPDO flag bits. |

---

## Platform Layer

### `Src/platform/gpio.c`
**Purpose:** GPIO for STM32F407.

| Function | Description |
|----------|-------------|
| `gpio_enable_clock(port)` | Enables AHB1 clock for GPIO port. |
| `gpio_set_mode(port_base, pin, mode)` | Sets MODER (input/output/af/analog). |
| `gpio_set_af(port_base, pin, af)` | Sets alternate function. |
| `gpio_set_speed()` | Sets OSPEEDR. |
| `gpio_set_pupd()` | Sets PUPDR. |
| `gpio_write()` | BSRR write. |
| `gpio_read()` | IDR read. |
| `gpio_toggle()` | ODR XOR. |

---

### `Inc/platform/gpio.h`
**Purpose:** GPIO types (gpio_port_t, gpio_mode_t, etc.) and API.

---

### `Inc/platform/stm32f407_regs.h`
**Purpose:** STM32F407 register base addresses and register macros (RCC, GPIO, I2C, SPI, ADC, TIM, DMA, SYSCFG, EXTI, NVIC).

---

### `Src/platform/i2c.c`
**Purpose:** I2C master implementation.

| Function | Description |
|----------|-------------|
| `i2c_init(inst, speed)` | Configures I2C instance. |
| `i2c_read_regs()` | Reads register(s) from device. |
| `i2c_write_regs()` | Writes register(s). |

---

### `Inc/platform/i2c.h`
**Purpose:** I2C API and instance type.

---

### `Src/platform/spi.c`
**Purpose:** SPI master implementation.

| Function | Description |
|----------|-------------|
| `spi_init(inst, speed, mode)` | Configures SPI. |
| `spi_transfer_dma()` | DMA transfer. |

---

### `Inc/platform/spi.h`
**Purpose:** SPI API.

---

### `Src/platform/adc.c`
**Purpose:** ADC driver (pressure, current channels).

---

### `Inc/platform/adc.h`
**Purpose:** ADC API.

---

### `Src/platform/timer.c`
**Purpose:** Timer (TIM6/TIM7) for HX711 and delays.

---

### `Inc/platform/timer.h`
**Purpose:** Timer API.

---

### `Src/platform/timer_irq.c`
**Purpose:** Timer interrupt handlers.

---

### `Src/platform/pwm.c`
**Purpose:** PWM (TIM2) for motor.

| Function | Description |
|----------|-------------|
| `pwm_init(tim, freq)` | Configures timer for PWM. |
| `pwm_set_duty(tim, ch, duty_0_100)` | Sets duty cycle. |

---

### `Inc/platform/pwm.h`
**Purpose:** PWM API (PWM_TIM_TAPE, etc.).

---

## Sensors

### `Src/sensors/as5600_driver.c`
**Purpose:** AS5600 magnetic encoder.

| Function | Description |
|----------|-------------|
| `as5600_init(ctx)` | Zeroes context, initializes I2C. |
| `as5600_read(ctx, cb, cb_ctx)` | Reads raw angle via I2C; computes angle_deg. |
| `as5600_get_result(ctx, out)` | Copies angle, speed_rpm, valid to encoder_data_t. |
| `as5600_update_speed(ctx, dt_s)` | Computes speed from angle delta. |

---

### `Inc/sensors/as5600_driver.h`
**Purpose:** AS5600 types (as5600_ctx_t) and API.

---

### `Src/sensors/hx711_driver.c`
**Purpose:** HX711 load cell driver – timer-based non-blocking bit-bang.

| Function | Description |
|----------|-------------|
| `hx711_init(ctx)` | Zeroes context, enables GPIO clocks. |
| `hx711_start_read(ctx, ch, cb, cb_ctx)` | Starts async read for channel (APPLICATOR, CONTAINER, TENSION). |
| `hx711_busy()` | True if read in progress. |
| `hx711_get_raw(ctx, ch, raw)` | Returns raw 24-bit value. |
| `hx711_raw_to_force(raw, scale, offset)` | Converts raw to force/mass. |
| `hx711_channel_valid(ctx, ch)` | True if channel read succeeded. |

---

### `Inc/sensors/hx711_driver.h`
**Purpose:** HX711 types and API.

---

### `Src/sensors/vl53l1x_driver.c`
**Purpose:** VL53L1X ToF distance sensor.

---

### `Inc/sensors/vl53l1x_driver.h`
**Purpose:** VL53L1X API.

---

### `Src/sensors/icm42688_driver.c`
**Purpose:** ICM42688 IMU.

---

### `Inc/sensors/icm42688_driver.h`
**Purpose:** ICM42688 API.

---

### `Src/sensors/adc_sensors.c`
**Purpose:** ADC-based pressure and current sensors.

---

### `Inc/sensors/adc_sensors.h`
**Purpose:** pressure_sensor_data_t, current_sensor_data_t, read functions.

---

### `Src/sensors/flow_sensor.c`
**Purpose:** YF-S201 flow sensor (pulse counting).

---

### `Inc/sensors/flow_sensor.h`
**Purpose:** flow_sensor_data_t, flow_sensor_update().

---

### `Src/sensors/digital_sensors.c`
**Purpose:** Tape presence (TCRT5000) and e-stop.

---

### `Inc/sensors/digital_sensors.h`
**Purpose:** digital_sensors_read(), digital_sensors_e_stop_triggered().

---

### `Inc/sensors/sensor_types.h`
**Purpose:** Common types: sensor_sample_t, distance_sensor_data_t, encoder_data_t, imu_data_t, loadcell_data_t, pressure_sensor_data_t, current_sensor_data_t, tape_presence_data_t, tape_tension_data_t, flow_sensor_data_t.

---

## System / Startup

### `Src/system_stm32f4xx.c`
**Purpose:** SystemInit (168 MHz HSE+PLL), SystemCoreClockUpdate.

---

### `Src/startup_stm32f407xx.S`
**Purpose:** Reset handler, vector table, default handlers.

---

### `Src/syscall.c`
**Purpose:** Newlib syscall stubs (_write, _read, etc.).

---

### `Src/sysmem.c`
**Purpose:** _sbrk for heap.

---

## Other Headers

### `Inc/async_result.h`
**Purpose:** Async result type (ASYNC_OK, ASYNC_ERR_*).

---

### `Inc/FreeRTOSConfig.h`
**Purpose:** FreeRTOS configuration (heap, tick rate, etc.).

---

## Build / CMake

### `cmake/soes.cmake`
**Purpose:** FetchContent for SOES; sets SOES_SOURCE_DIR, SOES_SRCS (esc.c, esc_coe.c, esc_eep.c, ecat_slv.c).

---

### `cmake/freertos.cmake`
**Purpose:** FetchContent for FreeRTOS kernel.

---

### `cmake/gnu-tools-for-stm32.cmake`
**Purpose:** ARM toolchain (arm-none-eabi-gcc); CPU_FLAGS for Cortex-M4; CMSIS_Dcore, CMSIS_Dfpu.

---

### `cmake/vscode_generated.cmake`
**Purpose:** Generated sources, includes, symbols, linker script.

---

## PDO Mapping Summary (Structured Protocol)

| RxPDO (Master → Slave) | TxPDO (Slave → Master) |
|------------------------|------------------------|
| Command (8b): 0=none, 1=engage, 2=start_priming, 3=start_taping, 4=stop_taping, 5=cut_tape, 6=pause, 7=resume, 8=retract, 9=reset_fault, 10=clean | State (8b): FSM state |
| Seq (8b): Master increments on each new command (sequencing) | CmdAck (8b): Echo of last processed command |
| ForceParam (16b): Force target ×10 N (0=use config) | SeqAck (8b): Echo of last processed seq |
| SpeedParam (16b): Speed target ×10 RPM (0=use config) | FaultFlags (16b) |
| FlowParam (16b): Flow target ×10 ml/min (0=use config) | StatusFlags (8b): comm_ok, fault, force_reached, corner, param_error |
| Flags (8b): bit0=corner | |
