/**
 * @file utypes.h
 * @brief SOES object dictionary storage - maps to RxPDO/TxPDO.
 *
 * Structured command protocol (production-style):
 * RxPDO (0x1600): Command word, sequence, parameters (force, speed, flow), flags
 * TxPDO (0x1A00): State, command ack, sequence ack, fault flags, status flags
 */

#ifndef UTYPES_H
#define UTYPES_H

#include "cc.h"

/* Command codes (RxPDO Command byte) - explicit, no ambiguous multi-bit */
#define CMD_CODE_NONE          0
#define CMD_CODE_ENGAGE        1
#define CMD_CODE_START_PRIMING 2
#define CMD_CODE_START_TAPING  3
#define CMD_CODE_STOP_TAPING   4
#define CMD_CODE_CUT_TAPE      5
#define CMD_CODE_PAUSE         6
#define CMD_CODE_RESUME        7
#define CMD_CODE_RETRACT       8
#define CMD_CODE_RESET_FAULT   9
#define CMD_CODE_CLEAN        10

/* RxPDO Flags bit0 = corner signal */
#define RX_FLAG_CORNER         0x01

/* TxPDO StatusFlags bits */
#define TX_FLAG_COMM_OK        0x01
#define TX_FLAG_FAULT          0x02
#define TX_FLAG_FORCE_REACHED  0x04
#define TX_FLAG_CORNER         0x08
#define TX_FLAG_PARAM_ERROR    0x10

typedef struct {
    uint32_t serial;

    /* TxPDO (0x1A00) - slave writes, master reads */
    struct {
        uint8_t State;       /* FSM state (BOOT=0, READY=1, ...) */
        uint8_t CmdAck;      /* Echo of last processed command */
        uint8_t SeqAck;      /* Echo of last processed sequence */
        uint16_t FaultFlags; /* Active fault bits */
        uint8_t StatusFlags; /* comm_ok, fault, force_reached, corner */
    } TxPDO;

    /* RxPDO (0x1600) - master writes, slave reads */
    struct {
        uint8_t Command;     /* Command code (CMD_CODE_*) */
        uint8_t Seq;         /* Master increments on each new command */
        uint16_t ForceParam;  /* Force target x10 (e.g. 400 = 40.0 N), 0=use config */
        uint16_t SpeedParam;  /* Speed target x10 RPM (e.g. 570 = 57.0), 0=use config */
        uint16_t FlowParam;   /* Flow target x10 ml/min, 0=use config */
        uint8_t Flags;        /* bit0=corner */
    } RxPDO;

    struct {
        uint32_t Multiplier;
    } Parameters;
} _Objects;

extern _Objects Obj;

#endif /* UTYPES_H */
