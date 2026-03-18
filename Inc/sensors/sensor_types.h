/**
 * @file sensor_types.h
 * @brief Common sensor data types and status.
 */

#ifndef SENSOR_TYPES_H
#define SENSOR_TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float value;
    bool  valid;
    uint32_t timestamp_ms;  /* Last successful read */
} sensor_sample_t;

typedef struct {
    float distance_mm;
    bool  valid;
} distance_sensor_data_t;

typedef struct {
    float angle_deg;
    float speed_rpm;
    bool  valid;
} encoder_data_t;

typedef struct {
    float accel_x;
    float accel_y;
    float accel_z;
    float gyro_x;
    float gyro_y;
    float gyro_z;
    bool  valid;
} imu_data_t;

typedef struct {
    float force_n;
    bool  valid;
} loadcell_data_t;

typedef struct {
    float pressure_kpa;
    bool  valid;
} pressure_sensor_data_t;

typedef struct {
    float current_a;
    bool  valid;
} current_sensor_data_t;

typedef struct {
    bool present;
    bool valid;
} tape_presence_data_t;

typedef struct {
    float tension_n;
    bool  valid;
} tape_tension_data_t;

typedef struct {
    float flow_ml_min;
    uint32_t pulse_count;
    bool  valid;
} flow_sensor_data_t;

#endif /* SENSOR_TYPES_H */
