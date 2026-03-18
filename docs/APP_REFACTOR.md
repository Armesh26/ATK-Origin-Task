# Application Layer Refactor

Refactored the firmware to move logic out of `main.c` into a dedicated application layer. `main.c` is now a minimal bootstrap; all shared state and task implementations live in the `app/` module.

## Before

- **main.c** (~280 lines): Platform init, sensor init, actuator init, three full task implementations, shared globals, PID setup, task creation

## After

### main.c (~15 lines)

```c
static app_ctx_t app_ctx;

int main(void)
{
    app_init(&app_ctx);
    app_run(&app_ctx);
    for (;;) { }
}
```

### New Structure

| File | Purpose |
|------|---------|
| `Inc/app/app.h` | `app_ctx_t` definition, `app_init()`, `app_run()` |
| `Src/app/app.c` | Platform/sensor/actuator init, PID setup, task creation |
| `Src/app/control_task.c` | Control task: fault eval, FSM, actuator output |
| `Src/app/sensor_task.c` | Sensor task: poll sensors, update `fault_inputs` |
| `Src/app/comm_task.c` | Comm task: EtherCAT cycle |

### app_ctx_t

Shared state passed into task entry points:

- `tick_ms`
- Sensor contexts: `as5600_ctx`, `hx711_ctx`, `vl53_ctx`, `icm_ctx`
- Control: `fsm_ctx`, `fault_ctx`, `fault_inputs`, `fault_status`, `fault_mutex`
- PID: `pid_force`, `pid_speed`

### Task Entry Points

- `app_control_task(void *pv)` – receives `app_ctx_t *`
- `app_sensor_task(void *pv)` – receives `app_ctx_t *`
- `app_comm_task(void *pv)` – receives `app_ctx_t *` (unused; comm is stateless)

### Build Changes

- Added `Src/app/*.c` to `cmake/vscode_generated.cmake`
- Added `Inc/app` to include paths
