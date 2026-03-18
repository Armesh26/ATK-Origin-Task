/**
 * @file ecat_comm.c
 * @brief EtherCAT/comm layer - heartbeat, structured commands, status, ack.
 *
 * SOES ecat_slv() runs in comm_cycle. RxPDO = command word, seq, params.
 * TxPDO = state, cmd/seq ack, fault flags, status flags.
 */

#include "comm/ecat_comm.h"
#include "comm/lan9252.h"
#include "app_config.h"
#include "platform/gpio.h"
#include "platform/stm32f407_regs.h"
#include "actuators/tb6612.h"
#include "actuators/solenoids.h"
#include "actuators/drv8313.h"
#include "actuators/pressure_output.h"
#include "ecat_slv.h"
#include "utypes.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/* SOES object dictionary storage - must be defined for slave_objectlist.c */
_Objects Obj;

static volatile fsm_cmd_t current_cmd;
static uint32_t last_heartbeat_tick_ms;
static bool lan9252_ok;
static uint32_t tick_ms;
static volatile bool lan9252_irq_pending;

/* Status for TxPDO - updated by control task via comm_set_status */
static volatile fsm_state_t comm_status_state;
static volatile uint32_t comm_status_fault_flags;
static volatile bool comm_force_reached;

/* Command acknowledgment - last processed command and seq */
static volatile uint8_t last_cmd_ack;
static volatile uint8_t last_seq_ack;

/* Parameter validation error - set when RxPDO params out of bounds */
static volatile bool comm_param_error;

/**
 * SOES safeoutput: called when slave leaves OP (comm loss, watchdog, INIT).
 * Drive outputs to safe state immediately.
 */
static void comm_safeoutput(void)
{
    current_cmd = CMD_NONE;
    Obj.RxPDO.Command = CMD_CODE_NONE;
    Obj.RxPDO.Seq = 0;
    tb6612_standby(true);
    solenoid_cutter(false);
    pressure_output_disable();
    drv8313_disable();
}

/**
 * Map Command code (RxPDO) to fsm_cmd_t.
 */
static fsm_cmd_t cmd_code_to_fsm(uint8_t code)
{
    switch (code) {
        case CMD_CODE_ENGAGE:        return CMD_ENGAGE;
        case CMD_CODE_START_PRIMING: return CMD_START_PRIMING;
        case CMD_CODE_START_TAPING:  return CMD_START_TAPING;
        case CMD_CODE_STOP_TAPING:   return CMD_STOP_TAPING;
        case CMD_CODE_CUT_TAPE:      return CMD_CUT_TAPE;
        case CMD_CODE_PAUSE:         return CMD_PAUSE;
        case CMD_CODE_RESUME:        return CMD_RESUME;
        case CMD_CODE_RETRACT:       return CMD_RETRACT;
        case CMD_CODE_RESET_FAULT:   return CMD_RESET_FAULT;
        case CMD_CODE_CLEAN:         return CMD_CLEAN;
        default:                     return CMD_NONE;
    }
}

/**
 * SOES callback: master has sent new RxPDO. Decode Command, update current_cmd.
 * Only accept new command when Seq changed (sequencing guarantee).
 */
void cb_set_outputs(void)
{
    uint8_t cmd_code = Obj.RxPDO.Command;
    uint8_t seq = Obj.RxPDO.Seq;
    fsm_state_t s = comm_status_state;

    /* Sequencing: only process when seq is new (master increments on each command) */
    if (seq != last_seq_ack) {
        last_seq_ack = seq;
        if (cmd_code == CMD_CODE_NONE) {
            current_cmd = CMD_NONE;
            last_cmd_ack = CMD_CODE_NONE;
        } else {
            fsm_cmd_t cmd = cmd_code_to_fsm(cmd_code);

            /* Context-dependent: PAUSE/RESUME, RETRACT/RESET_FAULT */
            if (cmd_code == CMD_CODE_PAUSE && s != FSM_STATE_TAPING)
                cmd = CMD_NONE;
            else if (cmd_code == CMD_CODE_RESUME && s != FSM_STATE_HOLD)
                cmd = CMD_NONE;
            else if (cmd_code == CMD_CODE_RETRACT && s != FSM_STATE_END)
                cmd = CMD_NONE;
            else if (cmd_code == CMD_CODE_RESET_FAULT && s != FSM_STATE_FAULT)
                cmd = CMD_NONE;

            current_cmd = cmd;
            last_cmd_ack = (cmd != CMD_NONE) ? cmd_code : CMD_CODE_NONE;
        }
    }
}

/**
 * SOES callback: prepare TxPDO for master.
 */
void cb_get_inputs(void)
{
    fsm_state_t s = comm_status_state;
    uint32_t faults = comm_status_fault_flags;
    bool ok = lan9252_ok && ((tick_ms - last_heartbeat_tick_ms) <= COMM_TIMEOUT_MS);

    Obj.TxPDO.State = (uint8_t)s;
    Obj.TxPDO.CmdAck = last_cmd_ack;
    Obj.TxPDO.SeqAck = last_seq_ack;
    Obj.TxPDO.FaultFlags = (uint16_t)(faults & 0xFFFF);
    Obj.TxPDO.StatusFlags = 0;
    if (ok) Obj.TxPDO.StatusFlags |= TX_FLAG_COMM_OK;
    if (s == FSM_STATE_FAULT || (faults & 0x7FF)) Obj.TxPDO.StatusFlags |= TX_FLAG_FAULT;
    if (comm_force_reached) Obj.TxPDO.StatusFlags |= TX_FLAG_FORCE_REACHED;
    if (Obj.RxPDO.Flags & RX_FLAG_CORNER) Obj.TxPDO.StatusFlags |= TX_FLAG_CORNER;
    if (comm_param_error) Obj.TxPDO.StatusFlags |= TX_FLAG_PARAM_ERROR;
}

void comm_init(void)
{
    current_cmd = CMD_NONE;
    last_heartbeat_tick_ms = 0;
    tick_ms = 0;
    lan9252_irq_pending = false;
    comm_status_state = FSM_STATE_BOOT;
    comm_status_fault_flags = 0;
    comm_force_reached = false;
    last_cmd_ack = 0;
    last_seq_ack = 0;
    comm_param_error = false;
    memset((void *)&Obj, 0, sizeof(Obj));

    lan9252_ok = lan9252_init();

    /* EXTI8 on PA8 for LAN9252 IRQ (active low) */
    gpio_enable_clock(GPIO_PORT_A);
    gpio_set_mode(GPIOA_BASE, SPI_ETHERCAT_IRQ_PIN, GPIO_MODE_INPUT);
    gpio_set_pupd(GPIOA_BASE, SPI_ETHERCAT_IRQ_PIN, GPIO_PUPD_UP);
    RCC_APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG_EXTICR3 = (SYSCFG_EXTICR3 & ~0xF) | SYSCFG_EXTICR3_EXTI8_PA;
    EXTI_FTSR |= EXTI_LINE8;
    EXTI_IMR |= EXTI_LINE8;
    NVIC_ISER(EXTI9_5_IRQn / 32) |= (1U << (EXTI9_5_IRQn % 32));

    if (lan9252_ok) {
        static esc_cfg_t config = {
            .user_arg = NULL,
            .use_interrupt = 0,
            .watchdog_cnt = 150,
            .skip_default_initialization = false,
            .set_defaults_hook = NULL,
            .pre_state_change_hook = NULL,
            .post_state_change_hook = NULL,
            .application_hook = NULL,
            .safeoutput_override = comm_safeoutput,
            .pre_object_download_hook = NULL,
            .post_object_download_hook = NULL,
            .pre_object_upload_hook = NULL,
            .post_object_upload_hook = NULL,
            .rxpdo_override = NULL,
            .txpdo_override = NULL,
            .esc_hw_interrupt_enable = NULL,
            .esc_hw_interrupt_disable = NULL,
            .esc_hw_eep_handler = NULL,
            .esc_check_dc_handler = NULL,
            .get_device_id = NULL,
        };
        ecat_slv_init(&config);
    }
}

void EXTI9_5_IRQHandler(void)
{
    if (EXTI_PR & EXTI_LINE8) {
        EXTI_PR = EXTI_LINE8;
        lan9252_irq_pending = true;
    }
}

bool comm_lan9252_irq_pending(void)
{
    if (lan9252_irq_pending) {
        lan9252_irq_pending = false;
        return true;
    }
    return false;
}

void comm_cycle(void)
{
    tick_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

    if (lan9252_ok) {
        (void)comm_lan9252_irq_pending();
        ecat_slv();
        last_heartbeat_tick_ms = tick_ms;
    } else {
        current_cmd = CMD_NONE;
    }
}

bool comm_get_ok(uint32_t now_ms)
{
    if (!lan9252_ok) return false;
    if ((now_ms - last_heartbeat_tick_ms) > COMM_TIMEOUT_MS)
        return false;
    return true;
}

fsm_cmd_t comm_get_cmd(void)
{
    return current_cmd;
}

void comm_set_status(fsm_state_t state, uint32_t fault_flags, bool force_reached)
{
    comm_status_state = state;
    comm_status_fault_flags = fault_flags;
    comm_force_reached = force_reached;
}

void comm_tick(uint32_t t)
{
    (void)t;
}

bool comm_get_corner_signal(void)
{
    return (Obj.RxPDO.Flags & RX_FLAG_CORNER) != 0;
}

float comm_get_force_target_n(void)
{
    uint16_t p = Obj.RxPDO.ForceParam;
    if (p == 0) return 0.0f;  /* 0 = use config default */
    float n = (float)p / 10.0f;
    if (n < FORCE_PARAM_MIN_N || n > FORCE_PARAM_MAX_N) {
        comm_param_error = true;
        return 0.0f;  /* Reject invalid, use config default */
    }
    return n;
}

float comm_get_speed_target_rpm(void)
{
    uint16_t p = Obj.RxPDO.SpeedParam;
    if (p == 0) return 0.0f;  /* 0 = use config default */
    float rpm = (float)p / 10.0f;
    if (rpm < SPEED_PARAM_MIN_RPM || rpm > SPEED_PARAM_MAX_RPM) {
        comm_param_error = true;
        return 0.0f;  /* Reject invalid, use config default */
    }
    return rpm;
}

float comm_get_flow_target_ml_min(void)
{
    uint16_t p = Obj.RxPDO.FlowParam;
    if (p == 0) return 0.0f;  /* 0 = use config default */
    float ml_min = (float)p / 10.0f;
    if (ml_min < FLOW_PARAM_MIN_ML_MIN || ml_min > FLOW_PARAM_MAX_ML_MIN) {
        comm_param_error = true;
        return 0.0f;  /* Reject invalid, use config default */
    }
    return ml_min;
}

void comm_clear_param_error(void)
{
    comm_param_error = false;
}
