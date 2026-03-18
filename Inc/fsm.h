/**
 * @file fsm.h
 * @brief Hierarchical state machine for taping tool.
 *
 * Non-blocking, event-driven. Commands handled globally across all states.
 */

#ifndef FSM_H
#define FSM_H

#include <stdint.h>
#include <stdbool.h>

/* --------------------------------------------------------------------------- 
 * States (top-level)
 * --------------------------------------------------------------------------- */
typedef enum {
    FSM_STATE_BOOT = 0,
    FSM_STATE_READY,
    FSM_STATE_PRIMING,
    FSM_STATE_ENGAGE,
    FSM_STATE_TAPING,
    FSM_STATE_END,
    FSM_STATE_HOLD,
    FSM_STATE_FAULT,
    FSM_STATE_COUNT
} fsm_state_t;

/* Nested: TAPING sub-states */
typedef enum {
    FSM_TAPING_NORMAL = 0,
    FSM_TAPING_CORNER,
    FSM_TAPING_SUB_COUNT
} fsm_taping_substate_t;

/* Sequential: END sub-states */
typedef enum {
    FSM_END_CUT = 0,
    FSM_END_CLEANING,
    FSM_END_RETRACT,
    FSM_END_SUB_COUNT
} fsm_end_substate_t;

/* --------------------------------------------------------------------------- 
 * Commands (from robot / EtherCAT)
 * --------------------------------------------------------------------------- */
typedef enum {
    CMD_NONE = 0,
    CMD_ENGAGE,
    CMD_START_PRIMING,
    CMD_START_TAPING,
    CMD_STOP_TAPING,
    CMD_CUT_TAPE,
    CMD_CLEAN,
    CMD_RETRACT,
    CMD_PAUSE,
    CMD_RESUME,
    CMD_RESET_FAULT,
    CMD_SET_PARAMETERS,
    CMD_HEARTBEAT,
    CMD_COUNT
} fsm_cmd_t;

/* --------------------------------------------------------------------------- 
 * FSM context
 * --------------------------------------------------------------------------- */
typedef struct fsm_ctx {
    fsm_state_t state;
    fsm_taping_substate_t taping_sub;
    fsm_end_substate_t end_sub;
    uint32_t fault_flags;
    uint32_t end_phase_t0_ms;  /* When current END sub-phase started */
    uint8_t cut_retry_count;   /* 0=first try, 1=retry done; E08 if tape still present after retry */
} fsm_ctx_t;

/* Callback: state entry - perform actions, return when done (non-blocking) */
typedef void (*fsm_entry_fn)(fsm_ctx_t *ctx);

/* Callback: state run - called every control tick */
typedef void (*fsm_run_fn)(fsm_ctx_t *ctx);

/* Callback: state exit */
typedef void (*fsm_exit_fn)(fsm_ctx_t *ctx);

typedef struct {
    fsm_entry_fn entry;
    fsm_run_fn   run;
    fsm_exit_fn  exit;
} fsm_state_handlers_t;

/* --------------------------------------------------------------------------- 
 * API
 * --------------------------------------------------------------------------- */

/**
 * @brief Initialize FSM. Call once at boot.
 */
void fsm_init(fsm_ctx_t *ctx);

/**
 * @brief Process one FSM tick. Call from control task every CONTROL_LOOP_PERIOD_MS.
 * @param ctx FSM context
 * @param cmd Current command (from comm layer, may be CMD_NONE)
 * @param tick_ms Current tick for END phase timing
 * @param tape_present Tape presence sensor (for cutter failure check in END_CUT)
 * @param corner_signal Robot signals corner approach (LED6, valid when in TAPING)
 */
void fsm_tick(fsm_ctx_t *ctx, fsm_cmd_t cmd, uint32_t tick_ms, bool tape_present,
              bool corner_signal);

/**
 * @brief Inject fault event. Forces transition to FAULT from any state.
 */
void fsm_fault(fsm_ctx_t *ctx, uint32_t fault_flags);

/**
 * @brief Get current state.
 */
fsm_state_t fsm_get_state(const fsm_ctx_t *ctx);

/**
 * @brief Get sub-state (valid when state is TAPING or END).
 */
void fsm_get_substate(const fsm_ctx_t *ctx,
                      fsm_taping_substate_t *taping,
                      fsm_end_substate_t *end);

/**
 * @brief Check if command is valid in current state.
 */
bool fsm_cmd_valid(const fsm_ctx_t *ctx, fsm_cmd_t cmd);

#endif /* FSM_H */
