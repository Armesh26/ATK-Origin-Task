/**
 * @file fsm.c
 * @brief Hierarchical state machine for taping tool.
 */

#include "fsm.h"
#include "fault.h"
#include "app_config.h"
#include <string.h>
#include <stdbool.h>

static fsm_state_t fsm_transitions[FSM_STATE_COUNT][CMD_COUNT];

static void fsm_init_transitions(void)
{
    memset(fsm_transitions, 0, sizeof(fsm_transitions));
    fsm_transitions[FSM_STATE_BOOT][CMD_NONE] = FSM_STATE_READY;
    fsm_transitions[FSM_STATE_READY][CMD_START_PRIMING] = FSM_STATE_PRIMING;
    fsm_transitions[FSM_STATE_READY][CMD_ENGAGE] = FSM_STATE_ENGAGE;
    fsm_transitions[FSM_STATE_PRIMING][CMD_ENGAGE] = FSM_STATE_ENGAGE;
    fsm_transitions[FSM_STATE_ENGAGE][CMD_START_TAPING] = FSM_STATE_TAPING;
    fsm_transitions[FSM_STATE_TAPING][CMD_STOP_TAPING] = FSM_STATE_END;
    fsm_transitions[FSM_STATE_TAPING][CMD_CUT_TAPE] = FSM_STATE_END;
    fsm_transitions[FSM_STATE_TAPING][CMD_PAUSE] = FSM_STATE_HOLD;
    fsm_transitions[FSM_STATE_END][CMD_RETRACT] = FSM_STATE_READY;
    fsm_transitions[FSM_STATE_HOLD][CMD_RESUME] = FSM_STATE_TAPING;
    fsm_transitions[FSM_STATE_FAULT][CMD_RESET_FAULT] = FSM_STATE_READY;
}

void fsm_init(fsm_ctx_t *ctx)
{
    static bool inited;
    if (!inited) { fsm_init_transitions(); inited = true; }
    if (!ctx) return;
    memset(ctx, 0, sizeof(fsm_ctx_t));
    ctx->state = FSM_STATE_BOOT;
}

void fsm_tick(fsm_ctx_t *ctx, fsm_cmd_t cmd, uint32_t tick_ms, bool tape_present,
              bool corner_signal)
{
    if (!ctx) return;

    if (ctx->fault_flags & 0x7FF) {  /* Any fault */
        ctx->state = FSM_STATE_FAULT;
    }

    /* TAPING sub-state: robot signals corner via LED6 */
    if (ctx->state == FSM_STATE_TAPING) {
        ctx->taping_sub = corner_signal ? FSM_TAPING_CORNER : FSM_TAPING_NORMAL;
    } else {
        ctx->taping_sub = FSM_TAPING_NORMAL;
    }

    if (ctx->state == FSM_STATE_FAULT) {
        /* CMD_RESET_FAULT only valid when E-stop released - caller must gate */
        if (cmd == CMD_RESET_FAULT) {
            ctx->fault_flags = 0;
            ctx->cut_retry_count = 0;
            ctx->state = FSM_STATE_READY;
        }
        return;
    }

    fsm_state_t next = fsm_transitions[ctx->state][cmd];
    if (next != 0) {
        ctx->state = next;
        if (next == FSM_STATE_END) {
            ctx->end_sub = FSM_END_CUT;
            ctx->cut_retry_count = 0;
        }
    }

    /* END state: advance sub-phases by duration */
    if (ctx->state == FSM_STATE_END) {
        if (ctx->end_phase_t0_ms == 0) ctx->end_phase_t0_ms = tick_ms;
        uint32_t elapsed = tick_ms - ctx->end_phase_t0_ms;
        uint32_t limit = 0;
        switch (ctx->end_sub) {
            case FSM_END_CUT:      limit = END_CUT_MS; break;
            case FSM_END_CLEANING: limit = END_CLEANING_MS; break;
            case FSM_END_RETRACT:  limit = END_RETRACT_MS; break;
            default: break;
        }
        if (limit != 0 && elapsed >= limit) {
            if (ctx->end_sub == FSM_END_CUT) {
                /* Cutter phase complete: check tape presence */
                if (tape_present) {
                    if (ctx->cut_retry_count >= 1) {
                        ctx->fault_flags |= FAULT_E08_CUTTER_FAILURE;
                        ctx->state = FSM_STATE_FAULT;
                    } else {
                        ctx->cut_retry_count = 1;
                        ctx->end_phase_t0_ms = tick_ms;  /* Retry cut */
                    }
                } else {
                    ctx->cut_retry_count = 0;
                    ctx->end_phase_t0_ms = tick_ms;
                    ctx->end_sub = FSM_END_CLEANING;
                }
            } else {
                ctx->end_phase_t0_ms = tick_ms;
                if (ctx->end_sub == FSM_END_CLEANING) ctx->end_sub = FSM_END_RETRACT;
            }
        }
    } else {
        ctx->end_phase_t0_ms = 0;
        ctx->cut_retry_count = 0;
    }
}

void fsm_fault(fsm_ctx_t *ctx, uint32_t fault_flags)
{
    if (!ctx) return;
    ctx->fault_flags |= fault_flags;
}

fsm_state_t fsm_get_state(const fsm_ctx_t *ctx)
{
    return ctx ? ctx->state : FSM_STATE_FAULT;
}

void fsm_get_substate(const fsm_ctx_t *ctx,
                      fsm_taping_substate_t *taping,
                      fsm_end_substate_t *end)
{
    if (!ctx) return;
    if (taping) *taping = ctx->taping_sub;
    if (end) *end = ctx->end_sub;
}

bool fsm_cmd_valid(const fsm_ctx_t *ctx, fsm_cmd_t cmd)
{
    if (!ctx) return false;
    return fsm_transitions[ctx->state][cmd] != 0;
}
