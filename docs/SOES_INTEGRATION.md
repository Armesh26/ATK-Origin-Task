# SOES (EtherCAT Slave) Integration

## Status: Complete

**Phase 1 (Done)**
- LAN9252: Fixed 32-bit read/write (7-byte SPI transfer)
- `Src/comm/esc_hw.c`: STM32 ESC HAL – implements `ESC_read`, `ESC_write`, `ESC_init`, `ESC_reset` for SOES

**Phase 2 (Done)**
- SOES added via FetchContent (`cmake/soes.cmake`)
- `Inc/ecat/ecat_options.h`, `Inc/ecat/cc.h`, `Inc/ecat/utypes.h`
- `Src/comm/slave_objectlist.c`: Object dictionary (RxPDO 0x1600, TxPDO 0x1A00)
- `ecat_slv_init()` in `comm_init()`, `ecat_slv()` in `comm_cycle()`
- Structured command protocol: RxPDO → `fsm_cmd_t`, TxPDO ← status + ack

## PDO Mapping (Structured Protocol)

Production-style command/status with:
- **Command word** (explicit codes, no ambiguous multi-bit)
- **Parameter support** (force, speed, flow – 0 = use config default)
- **Command acknowledgment** (CmdAck, SeqAck echo)
- **Sequencing guarantee** (master increments Seq; slave processes only when Seq changed)

| Direction | Object | Size | Content |
|-----------|--------|------|---------|
| RxPDO (0x1600) | 0x7000 | 9 B | Command (8b), Seq (8b), ForceParam (16b), SpeedParam (16b), FlowParam (16b), Flags (8b, bit0=corner) |
| TxPDO (0x1A00) | 0x6000 | 6 B | State (8b), CmdAck (8b), SeqAck (8b), FaultFlags (16b), StatusFlags (8b: comm_ok, fault, force_reached, corner) |

**Command codes:** 0=none, 1=engage, 2=start_priming, 3=start_taping, 4=stop_taping, 5=cut_tape, 6=pause, 7=resume, 8=retract, 9=reset_fault, 10=clean.

## Callbacks

- `cb_set_outputs()`: Maps `Obj.RxPDO` → `current_cmd` (fsm_cmd_t). Processes only when Seq changed.
- `cb_get_inputs()`: Maps status → `Obj.TxPDO` (State, CmdAck, SeqAck, FaultFlags, StatusFlags)
- `safeoutput_override`: Zero command, drive actuators to safe (motor standby, solenoids off). Called when slave leaves OP (comm loss, watchdog, INIT).

## Build

Requires ARM cross-compiler (arm-none-eabi-gcc). Configure and build:

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/gnu-tools-for-stm32.cmake -DCMSIS_Dcore=Cortex-M4 -DCMSIS_Dfpu=SP_FPU
cmake --build build
```

## ESC HAL (esc_hw.c)

| Function    | Purpose                                      |
|------------|-----------------------------------------------|
| `ESC_read` | Read ESC registers (CSR) or PRAM (0x1000+)   |
| `ESC_write`| Write ESC registers or PRAM                   |
| `ESC_init` | Called after `lan9252_init()` – no-op here   |
| `ESC_reset`| Reset ESC – no-op                             |

## Safety (Industrial-Grade)

- **Parameter validation:** ForceParam, SpeedParam bounds-checked (MIN/MAX); invalid → PARAM_ERROR in StatusFlags, use config default.
- **Comm loss:** E10 fault forces FAULT state; control uses CMD_NONE when `!comm_get_ok()`.
- **Safe output:** SOES `safeoutput_override` drives motor standby, solenoids off when slave leaves OP.
- **Safe default on reset:** TB6612 STBY low, solenoids low at init (GPIO default OFF).
- **IWDG:** 80 ms timeout. Fed only when control, sensor, and comm tasks all report healthy (multi-task coverage).

## References

- [SOES GitHub](https://github.com/OpenEtherCATsociety/SOES)
- [Raspberry LAN9252 demo](https://github.com/OpenEtherCATsociety/SOES/tree/master/applications/raspberry_lan9252demo)
