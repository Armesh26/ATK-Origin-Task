# Programming Concepts in 10xembed – Interview Study Guide

Every concept used in this codebase, with file:line references.

---

## 1. C Language Fundamentals

### 1.1 `volatile` – Prevent Compiler Optimization on Hardware/ISR-Shared Data

**Why:** Compiler may optimize away reads of variables changed by interrupts or hardware. `volatile` forces a read from memory every time.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:25-41` | `current_cmd`, `lan9252_irq_pending`, `comm_status_state`, etc. – shared between ISR and tasks |
| `Src/sensors/digital_sensors.c:19` | `e_stop_isr_flag` – set in EXTI ISR, read in task |
| `Src/sensors/flow_sensor.c:20` | `flow_pulse_count` – incremented in EXTI ISR |
| `Inc/platform/stm32f407_regs.h:51-66` | `*(volatile uint32_t *)` – memory-mapped I/O registers |
| `Src/platform/gpio.c:62,72,79` | Pointers to GPIO BSRR, IDR, ODR |
| `Inc/app/app.h:29-31` | `health_control`, `health_sensor`, `health_comm` – shared across tasks |

### 1.2 `static` – File Scope and Persistent State

**Why:** Limits visibility to file (internal linkage) or preserves value across calls (local static).

| Location | Usage |
|----------|-------|
| `Src/app/app.c:28-50` | `platform_init`, `sensors_init`, `actuators_init` – file-local helpers |
| `Src/comm/ecat_comm.c:25-41,47,60` | Module state, `comm_safeoutput`, `cmd_code_to_fsm` |
| `Src/control/fsm.c:12,14,32` | `fsm_transitions` table, `fsm_init_transitions`, `inited` flag |
| `Src/sensors/hx711_driver.c:20-53` | Pin table, state enum, async context struct |
| `Src/platform/timer.c:10-14` | Timer bases, callbacks, contexts |
| `Src/main.c:9` | `app_ctx` – single instance, program lifetime |

### 1.3 `const` – Read-Only Data

**Why:** Puts constant data in flash, documents immutability, catches accidental writes.

| Location | Usage |
|----------|-------|
| `Src/comm/slave_objectlist.c:13-79` | `acName*` strings, `SDO*` arrays – object dictionary |
| `Src/control/fault.c:11` | `fault_priority[]` – lookup table |
| `Src/platform/i2c.c:13-14` | `i2c_bases[]`, `rcc_apb1_i2c_en[]` |
| `Src/control/pid.c:9` | `const pid_params_t *params` – input not modified |
| `Src/comm/esc_hw.c:95,137` | `const uint8_t *buf` in write functions |

### 1.4 `typedef` and `struct` – Custom Types

**Why:** Clear types, encapsulation, easier refactoring.

| Location | Usage |
|----------|-------|
| `Inc/app/app.h:25-41` | `app_ctx_t` – application context |
| `Inc/fsm.h:67-75` | `fsm_ctx_t`, `fsm_state_handlers_t` |
| `Inc/pid.h` | `pid_params_t`, `pid_ctx_t` |
| `Inc/ecat/utypes.h:37-61` | `_Objects` – PDO data layout |
| `Inc/sensors/sensor_types.h` | `encoder_data_t`, `loadcell_data_t`, etc. |

### 1.5 `enum` – Named Constants

**Why:** Type-safe state/command codes, better readability than magic numbers.

| Location | Usage |
|----------|-------|
| `Inc/fsm.h:17-43` | `fsm_state_t`, `fsm_taping_substate_t`, `fsm_end_substate_t`, `fsm_cmd_t` |
| `Src/sensors/hx711_driver.c:31-39` | `hx711_state_t` – HX711 state machine |
| `Inc/actuators/tb6612.h` | `tb6612_dir_t` (CW, CCW, STOP) |

### 1.6 Bitwise Operations

**Why:** Compact flags, register control, masks.

| Location | Usage |
|----------|-------|
| `Src/control/fsm.c:44` | `ctx->fault_flags & 0x7FF` – any critical fault |
| `Src/comm/ecat_comm.c:107-110` | `StatusFlags \|= TX_FLAG_*` – set bits |
| `Src/comm/ecat_comm.c:237` | `Obj.RxPDO.Flags & RX_FLAG_CORNER` – test bit |
| `Src/comm/ecat_comm.c:154-157` | `SYSCFG_EXTICR3 & ~0xF`, `EXTI_FTSR \|= EXTI_LINE8` |
| `Inc/platform/stm32f407_regs.h:135-146` | `RCC_AHB1ENR_GPIOAEN`, `(1<<0)` style |

### 1.7 Preprocessor Macros

**Why:** Compile-time constants, conditional compilation, register definitions.

| Location | Usage |
|----------|-------|
| `Inc/app_config.h` | `CONTROL_LOOP_PERIOD_MS`, `FORCE_TARGET_N`, pin defines |
| `Inc/platform/stm32f407_regs.h` | `GPIO_MODER(port)`, `RCC_CR`, `IWDG_KR` |
| `Inc/ecat/utypes.h:15-35` | `CMD_CODE_*`, `TX_FLAG_*`, `RX_FLAG_*` |
| `#ifndef` / `#define` / `#endif` | Header guards in all `.h` files |

---

## 2. Memory and Pointers

### 2.1 Memory-Mapped I/O

**Why:** Hardware registers are at fixed addresses; access via pointers.

| Location | Usage |
|----------|-------|
| `Inc/platform/stm32f407_regs.h:51-66` | `*(volatile uint32_t *)(RCC_BASE + 0x00)` |
| `Src/platform/gpio.c:62,72,79` | `volatile uint32_t *bsrr`, `*idr`, `*odr` |
| `Src/platform/iwdg.c` | `IWDG_KR`, `IWDG_PR`, `IWDG_RLR` |

### 2.2 Pointers to Structs – Context Pattern

**Why:** Pass a single context to functions instead of many arguments.

| Location | Usage |
|----------|-------|
| `Src/app/control_task.c:17` | `app_ctx_t *ctx` – full app state |
| `Src/control/fsm.c:39-41` | `fsm_tick(ctx, cmd, ...)` |
| `Src/control/pid.c:9-16` | `pid_init(ctx, params)` |
| All sensor drivers | `*ctx` for instance state |

### 2.3 `memcpy` – Block Copy

**Why:** Copy structs, zero init, avoid manual loops.

| Location | Usage |
|----------|-------|
| `Src/app/control_task.c:27` | Copy `fault_inputs` under mutex |
| `Src/app/sensor_task.c:87` | Copy `local` → `ctx->fault_inputs` |
| `Src/control/fsm.c:17` | `memset(fsm_transitions, 0, ...)` |
| `Src/control/pid.c:13` | `memcpy(&ctx->params, params, ...)` |

### 2.4 Null Checks / Guard Clauses

**Why:** Defensive programming, avoid crashes on bad input.

| Location | Usage |
|----------|-------|
| `Src/app/control_task.c:18` | `if (!ctx) return;` |
| `Src/control/fsm.c:42` | `if (!ctx) return;` |
| `Src/control/pid.c:11,19,30` | `if (!ctx \|\| !params) return;` |
| `Src/comm/ecat_comm.c:47` | `if (!ctx) return` in `comm_safeoutput` (implicit via usage) |

---

## 3. RTOS (FreeRTOS)

### 3.1 Task Creation

**Why:** Concurrent execution of control, sensors, comm.

| Location | Usage |
|----------|-------|
| `Src/app/app.c:89-91` | `xTaskCreate(app_control_task, "ctrl", CONTROL_STACK, ctx, 2, NULL)` |
| `Src/app/app.c:93` | `vTaskStartScheduler()` – never returns |

### 3.2 Task Delay – Deterministic Timing

**Why:** Fixed loop period without busy-wait.

| Location | Usage |
|----------|-------|
| `Src/app/control_task.c:122` | `vTaskDelayUntil(&last, pdMS_TO_TICKS(1))` – 1 ms loop |
| `Src/app/sensor_task.c:93` | `vTaskDelayUntil(&last, pdMS_TO_TICKS(10))` – 10 ms |
| `Src/app/comm_task.c:18` | `vTaskDelayUntil(&last, pdMS_TO_TICKS(1))` – 1 ms |
| `Src/app/sensor_task.c:32,39,46` | `vTaskDelay(pdMS_TO_TICKS(1))` – yield while HX711 busy |

### 3.3 Mutex – Shared Data Protection

**Why:** `fault_inputs` written by sensor task, read by control task; avoid torn reads.

| Location | Usage |
|----------|-------|
| `Src/app/app.c:66` | `xSemaphoreCreateMutex()` |
| `Src/app/control_task.c:26-28` | `xSemaphoreTake` → `memcpy` → `xSemaphoreGive` |
| `Src/app/sensor_task.c:86-88` | Same pattern for writing |

### 3.4 Task Priorities

**Why:** Control (2) runs before sensor/comm (1) when both ready.

| Location | Usage |
|----------|-------|
| `Src/app/app.c:89-91` | Priority 2 for control, 1 for sensor and comm |

---

## 4. Interrupts and ISRs

### 4.1 Interrupt Service Routine (ISR)

**Why:** React to hardware events (GPIO, timer) with minimal latency.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:186-191` | `EXTI9_5_IRQHandler` – LAN9252 IRQ, set flag |
| `Src/sensors/digital_sensors.c:37` | `EXTI2_IRQHandler` – e-stop |
| `Src/sensors/flow_sensor.c:41` | `EXTI1_IRQHandler` – flow pulse |
| `Src/platform/timer_irq.c:8,13` | `TIM6_DAC_IRQHandler`, `TIM7_IRQHandler` – timer callbacks |

### 4.2 ISR → Task Communication (Flag Pattern)

**Why:** Keep ISR short; do work in task.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:29,186-191` | `lan9252_irq_pending` set in ISR, polled in `comm_cycle` |
| `Src/sensors/digital_sensors.c:19` | `e_stop_isr_flag` – set in ISR, read in `digital_sensors_read` |

### 4.3 NVIC – Interrupt Enable

**Why:** CPU must be told which interrupts are enabled.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:157` | `NVIC_ISER(EXTI9_5_IRQn / 32) \|= (1U << (EXTI9_5_IRQn % 32))` |
| `Src/platform/timer.c:54-57` | Enable TIM6/TIM7 IRQ in NVIC |

---

## 5. Design Patterns

### 5.1 State Machine (FSM)

**Why:** Clear, table-driven behavior for tool lifecycle.

| Location | Usage |
|----------|-------|
| `Src/control/fsm.c:12` | `fsm_transitions[state][cmd]` – 2D lookup table |
| `Src/control/fsm.c:14-28` | `fsm_init_transitions` – fill table |
| `Src/control/fsm.c:65-71` | `next = fsm_transitions[ctx->state][cmd]; if (next) ctx->state = next` |
| `Inc/fsm.h:17-43` | States: BOOT, READY, PRIMING, ENGAGE, TAPING, END, HOLD, FAULT |

### 5.2 Callback / Function Pointer

**Why:** Decouple timer from HX711; generic timer API.

| Location | Usage |
|----------|-------|
| `Inc/platform/timer.h` | `typedef void (*timer_cb_fn)(void *ctx)` |
| `Src/platform/timer.c:12-13,44-47,61-66` | `tim_cbs`, `tim_ctxs`, `tim_basic_set_callback`, invoke in IRQ |
| `Src/sensors/hx711_driver.c:53-54` | `hx711_timer_cb` – registered with timer |
| `Src/comm/ecat_comm.c:148` | `safeoutput_override` – SOES calls our function |

### 5.3 Lookup Table

**Why:** O(1) mapping instead of long switch/if chains.

| Location | Usage |
|----------|-------|
| `Src/control/fsm.c:12,17-27` | `fsm_transitions[state][cmd]` |
| `Src/control/fault.c:11-14` | `fault_priority[]` – fault code → display order |
| `Src/platform/i2c.c:13-14` | `i2c_bases[]`, `rcc_apb1_i2c_en[]` |
| `Src/sensors/hx711_driver.c:20-30` | `hx711_pins[hx711_async.ch]` |

### 5.4 Singleton / Initialization Guard

**Why:** Run init once (e.g. FSM table).

| Location | Usage |
|----------|-------|
| `Src/control/fsm.c:32-33` | `static bool inited; if (!inited) { fsm_init_transitions(); inited = true; }` |

---

## 6. Control Theory

### 6.1 PID Controller

**Why:** Closed-loop control for speed and force.

| Location | Usage |
|----------|-------|
| `Src/control/pid.c:27-50` | `pid_compute` – error, integral, derivative, anti-windup |
| `Src/app/control_task.c:93-96` | Speed PID for tape motor |
| `Src/app/control_task.c:99-100` | Force PID for applicator solenoid |
| `Inc/pid.h` | `pid_params_t` – kp, ki, kd, dt, limits |

### 6.2 Anti-Windup

**Why:** Limit integral when output saturates to avoid overshoot.

| Location | Usage |
|----------|-------|
| `Src/control/pid.c:36-39` | Clamp `ctx->integral` to `integral_max` |

---

## 7. Embedded Hardware

### 7.1 GPIO – Digital I/O

**Why:** Drive outputs (motor, solenoids), read inputs (e-stop, tape presence).

| Location | Usage |
|----------|-------|
| `Src/platform/gpio.c` | `gpio_set_mode`, `gpio_write`, `gpio_read` |
| `Src/actuators/tb6612.c:18-20` | IN1, IN2, STBY as outputs |
| `Src/actuators/solenoids.c:14-16` | Cutter, applicator outputs |
| `Src/sensors/digital_sensors.c` | Tape presence, e-stop inputs |

### 7.2 PWM – Motor Speed

**Why:** Variable duty cycle for DC motor.

| Location | Usage |
|----------|-------|
| `Src/platform/pwm.c` | `pwm_init`, `pwm_set_duty` |
| `Src/actuators/tb6612.c:24,46` | 20 kHz PWM, duty 0–100% |

### 7.3 I2C – Sensor Bus

**Why:** Shared bus for AS5600, HX711 (via bit-bang), VL53L1X, ICM42688.

| Location | Usage |
|----------|-------|
| `Src/platform/i2c.c` | `i2c_init`, `i2c_read_regs`, `i2c_write_regs` |
| `Src/sensors/as5600_driver.c` | Read angle/speed |
| `Src/sensors/vl53l1x_driver.c` | ToF distance |
| `Src/sensors/icm42688_driver.c` | IMU |

### 7.4 SPI – EtherCAT (LAN9252)

**Why:** High-speed interface for EtherCAT PHY.

| Location | Usage |
|----------|-------|
| `Src/platform/spi.c` | `spi_transfer`, `spi_transfer_dma` |
| `Src/comm/lan9252.c` | 32-bit read/write at 30 MHz |

### 7.5 ADC – Analog Sensors

**Why:** Pressure, current.

| Location | Usage |
|----------|-------|
| `Src/platform/adc.c` | DMA-based ADC |
| `Src/sensors/adc_sensors.c` | Pressure (MPX5010), current (ACS712) |

### 7.6 DMA – Zero-Copy Transfers

**Why:** Offload SPI/ADC from CPU.

| Location | Usage |
|----------|-------|
| `Src/platform/spi.c:116-130` | `spi1_dma_wait_tx`, `spi1_dma_wait_rx` |
| `Src/platform/adc.c` | ADC DMA for continuous sampling |

### 7.7 Watchdog (IWDG)

**Why:** Reset MCU if control loop stalls.

| Location | Usage |
|----------|-------|
| `Src/platform/iwdg.c` | `iwdg_init`, `iwdg_feed` |
| `Src/app/control_task.c:114-120` | Feed only when all tasks healthy |

---

## 8. Communication Protocols

### 8.1 EtherCAT / SOES

**Why:** Industrial fieldbus for robot control.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c` | `ecat_slv()`, `cb_set_outputs`, `cb_get_inputs` |
| `Src/comm/slave_objectlist.c` | CoE object dictionary |
| `Src/comm/esc_hw.c` | ESC HAL – PRAM/CSR read/write |

### 8.2 Structured Protocol (Command/Seq/Params)

**Why:** Explicit commands, sequencing, parameter support.

| Location | Usage |
|----------|-------|
| `Inc/ecat/utypes.h:37-56` | `RxPDO` (Command, Seq, ForceParam, SpeedParam, Flags) |
| `Src/comm/ecat_comm.c:69-91` | `seq != last_seq_ack` – process only new commands |
| `Src/comm/ecat_comm.c:102-105` | `CmdAck`, `SeqAck` – echo for master |

---

## 9. Error Handling and Safety

### 9.1 Fault Flags / Bitmask

**Why:** Multiple faults, priority ordering.

| Location | Usage |
|----------|-------|
| `Src/control/fault.c` | `fault_flags` – E01–E11, E20–E29 |
| `Src/control/fsm.c:44` | `fault_flags & 0x7FF` – any critical |
| `Src/app/control_task.c:33-34` | `fsm_fault(ctx, fault_flags)` |

### 9.2 Parameter Validation / Bounds Checking

**Why:** Reject invalid RxPDO values.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:255-278` | `FORCE_PARAM_MIN/MAX`, `SPEED_PARAM_MIN/MAX` |
| `comm_param_error` | Set when out of range; reported in StatusFlags |

### 9.3 Safe Default on Reset

**Why:** Actuators off after power-up or reset.

| Location | Usage |
|----------|-------|
| `Src/actuators/tb6612.c:20` | STBY low at init |
| `Src/actuators/solenoids.c:15-16` | Both solenoids low |

### 9.4 Safe Output Callback

**Why:** Drive safe state when EtherCAT leaves OP.

| Location | Usage |
|----------|-------|
| `Src/comm/ecat_comm.c:47-55` | `comm_safeoutput` – motor standby, solenoids off |

---

## 10. Async / Non-Blocking Patterns

### 10.1 State Machine for Async Operation

**Why:** HX711 bit-bang without blocking.

| Location | Usage |
|----------|-------|
| `Src/sensors/hx711_driver.c:31-39` | `HX711_STATE_IDLE`, `WAIT_DOUT`, `SHIFT_HIGH`, etc. |
| `Src/sensors/hx711_driver.c:63-110` | `switch (hx711_async.state)` in timer callback |

### 10.2 Callback on Completion

**Why:** Notify caller when async op finishes.

| Location | Usage |
|----------|-------|
| `Src/sensors/hx711_driver.c:49-50` | `cb`, `cb_ctx` in async context |
| `Inc/sensors/hx711_driver.h` | `hx711_start_read(ctx, ch, cb, cb_ctx)` |

### 10.3 Polling with Yield

**Why:** Wait for HX711 without spinning.

| Location | Usage |
|----------|-------|
| `Src/app/sensor_task.c:32,39,46` | `while (hx711_busy()) vTaskDelay(pdMS_TO_TICKS(1))` |

---

## 11. Assembly (Minimal)

### 11.1 Inline Assembly

**Why:** CPU-specific (e.g. barriers).

| Location | Usage |
|----------|-------|
| `Src/system_stm32f4xx.c:12` | `__asm volatile ("dsb" ::: "memory")` – data sync barrier |

---

## Quick Reference – “Where is X?”

| Concept | Primary File(s) |
|---------|-----------------|
| volatile | `ecat_comm.c`, `stm32f407_regs.h`, `app.h` |
| mutex | `app.c`, `control_task.c`, `sensor_task.c` |
| FSM | `fsm.c`, `fsm.h` |
| PID | `pid.c`, `control_task.c` |
| ISR | `ecat_comm.c`, `digital_sensors.c`, `flow_sensor.c`, `timer_irq.c` |
| callback | `timer.c`, `hx711_driver.c`, `ecat_comm.c` |
| memory-mapped I/O | `stm32f407_regs.h`, `gpio.c` |
| watchdog | `iwdg.c`, `control_task.c` |
| EtherCAT | `ecat_comm.c`, `slave_objectlist.c`, `esc_hw.c` |
