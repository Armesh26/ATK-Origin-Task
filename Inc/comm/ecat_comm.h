/**
 * @file ecat_comm.h
 * @brief EtherCAT/comm layer - heartbeat, commands, status.
 *
 * SOES ecat_slv() runs in comm_cycle. RxPDO (LEDs) = commands from master,
 * TxPDO (Buttons) = status to master.
 */

#ifndef ECAT_COMM_H
#define ECAT_COMM_H

#include <stdbool.h>
#include <stdint.h>
#include "fsm.h"

/**
 * @brief Initialize comm layer (LAN9252, SOES).
 */
void comm_init(void);

/**
 * @brief Run comm cycle - call from comm task every COMM_CYCLE_PERIOD_MS.
 * Runs ecat_slv(), processes RxPDO, updates TxPDO.
 */
void comm_cycle(void);

/**
 * @brief True if EtherCAT/comm link is healthy (heartbeat received within timeout).
 * @param tick_ms Current tick for timeout check.
 */
bool comm_get_ok(uint32_t tick_ms);

/**
 * @brief Get current command from master (RxPDO).
 */
fsm_cmd_t comm_get_cmd(void);

/**
 * @brief Notify comm layer of tick (for heartbeat timeout).
 */
void comm_tick(uint32_t tick_ms);

/**
 * @brief True if LAN9252 IRQ fired (cleared on read). For comm_cycle.
 */
bool comm_lan9252_irq_pending(void);

/**
 * @brief Update status for TxPDO. Call from control task after fsm_tick.
 * @param state Current FSM state
 * @param fault_flags Active fault flags (0 = none)
 * @param force_reached True when in ENGAGE and contact force >= target (notify robot)
 */
void comm_set_status(fsm_state_t state, uint32_t fault_flags, bool force_reached);

/**
 * @brief Corner signal from master (RxPDO Flags bit0). Valid when in TAPING.
 * @return true if robot signals corner approach
 */
bool comm_get_corner_signal(void);

/**
 * @brief Force target from RxPDO (N). 0 = use FORCE_TARGET_N from config.
 */
float comm_get_force_target_n(void);

/**
 * @brief Speed target from RxPDO (RPM). 0 = use TAPE_SPEED_* from config.
 */
float comm_get_speed_target_rpm(void);

/**
 * @brief Flow target from RxPDO (ml/min). 0 = use FLOW_TARGET_ML_MIN from config.
 */
float comm_get_flow_target_ml_min(void);

/**
 * @brief Clear param_error flag. Call at start of control cycle before reading params.
 */
void comm_clear_param_error(void);

#endif /* ECAT_COMM_H */
