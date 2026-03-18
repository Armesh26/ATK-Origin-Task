/**
 * @file fault.h
 * @brief Fault detection, priority ordering, and status reporting.
 *
 * Non-blocking evaluation each control cycle.
 */

#ifndef FAULT_H
#define FAULT_H

#include <stdint.h>
#include <stdbool.h>

/* --------------------------------------------------------------------------- 
 * Fault codes (match PDF spec)
 * --------------------------------------------------------------------------- */
#define FAULT_E01_TAPE_BREAK        (1U << 0)
#define FAULT_E02_TAPE_JAM          (1U << 1)
#define FAULT_E03_COMPOUND_EMPTY    (1U << 2)
#define FAULT_E04_NO_FLOW           (1U << 3)
#define FAULT_E05_LOSS_OF_CONTACT   (1U << 4)
#define FAULT_E06_LOW_PRESSURE      (1U << 5)
#define FAULT_E07_MOTOR_OVERCURRENT (1U << 6)
#define FAULT_E08_CUTTER_FAILURE    (1U << 7)
#define FAULT_E09_SYNC_ERROR        (1U << 8)
#define FAULT_E10_COMM_LOSS        (1U << 9)
#define FAULT_E11_EMERGENCY_STOP    (1U << 10)
#define FAULT_E20_DISTANCE_SENSOR   (1U << 20)
#define FAULT_E21_ENCODER           (1U << 21)
#define FAULT_E22_IMU               (1U << 22)
#define FAULT_E23_FORCE_LOADCELL    (1U << 23)
#define FAULT_E24_HX711             (1U << 24)
#define FAULT_E25_PRESSURE_SENSOR   (1U << 25)
#define FAULT_E26_CURRENT_SENSOR    (1U << 26)
#define FAULT_E27_TAPE_PRESENCE     (1U << 27)
#define FAULT_E28_FLOW_SENSOR       (1U << 28)
#define FAULT_E29_COMPOUND_LOADCELL (1U << 29)

#define WARN_W01_TAPE_LOW           (1U << 0)
#define WARN_W02_COMPOUND_LOW       (1U << 1)
#define WARN_W03_FLOW_DEVIATION     (1U << 2)
#define WARN_W04_CONTACT_INSTABLE   (1U << 3)
#define WARN_W05_HIGH_MOTOR_LOAD    (1U << 4)

/* Priority order for reporting (highest first) */
#define FAULT_PRIORITY_COUNT        16
#define FAULT_LIST_MAX              8U

typedef struct {
    uint32_t fault_flags;
    uint32_t warning_flags;
    uint8_t  fault_count;
    uint8_t  fault_list[FAULT_LIST_MAX];  /* Sorted by priority */
    uint32_t sensor_status_flags;        /* Per-sensor valid/fail */
} fault_status_t;

typedef struct fault_ctx {
    uint32_t prev_faults;
    uint32_t contact_loss_t0_ms;   /* When contact was lost */
    uint32_t flow_low_t0_ms;       /* When flow went low */
} fault_ctx_t;

/* Inputs for fault evaluation (from sensor/control layer) */
typedef struct {
    bool tape_present;
    bool tape_motor_active;
    float tape_speed_rpm;
    float tape_motor_current_a;
    float pump_motor_current_a;
    float compound_mass_kg;
    float flow_rate_ml_min;
    float contact_force_n;
    float tape_tension_n;
    float pressure_kpa;
    float wall_distance_mm;
    bool comm_ok;
    bool e_stop_active;
    bool distance_sensor_ok;
    bool encoder_ok;
    bool imu_ok;
    bool force_loadcell_ok;
    bool hx711_ok;
    bool pressure_sensor_ok;
    bool current_sensor_ok;
    bool tape_presence_ok;
    bool flow_sensor_ok;
    bool compound_loadcell_ok;
    bool tension_loadcell_ok;
} fault_inputs_t;

/**
 * @brief Initialize fault detector.
 */
void fault_init(fault_ctx_t *ctx);

/**
 * @brief Evaluate faults. Call every control cycle.
 * @param ctx Fault context (holds timeout state)
 * @param inputs Current sensor/state values
 * @param status Output: updated fault flags and list
 * @param tick_ms Current tick (for timeout logic)
 * @return true if any critical fault (→ FSM FAULT)
 */
bool fault_evaluate(fault_ctx_t *ctx, const fault_inputs_t *inputs, fault_status_t *status,
                   uint32_t tick_ms);

/**
 * @brief Clear faults (after reset).
 */
void fault_clear(fault_ctx_t *ctx);

/**
 * @brief Build priority-ordered fault list from flags.
 */
void fault_build_list(uint32_t fault_flags, uint32_t warning_flags,
                     uint8_t *list, uint8_t *count);

#endif /* FAULT_H */
