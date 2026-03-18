/**
 * @file app_config.h
 * @brief Application configuration: pin assignments, constants, timing.
 *
 * Target: STM32F407VGT6 (LQFP100). All pins validated for this MCU.
 * Debug: Use SWD (PA13/PA14) not JTAG - frees PA15, PB3, PB4 for peripherals.
 *
 * Pinout summary (design circuit to match):
 *   PA0  - ADC pressure (MPX5010)
 *   PA1  - ADC tape motor current (ACS712)
 *   PA2  - ADC pump motor current (ACS712)
 *   PA4  - SPI CS (LAN9252)
 *   PA5  - SPI SCK
 *   PA6  - SPI MISO
 *   PA7  - SPI MOSI
 *   PA8  - LAN9252 IRQ (EXTI)
 *   PB0  - Motor IN1 (TB6612)
 *   PB1  - Motor IN2
 *   PB2  - Motor STBY
 *   PB6  - I2C SCL (VL53L1X, AS5600, ICM-42688)
 *   PB7  - I2C SDA
 *   PB10 - Cutter solenoid
 *   PB4  - Pressure regulator (PWM, TIM3 CH1) - was applicator
 *   PC0  - Tape presence (TCRT5000)
 *   PC1  - Flow sensor (YF-S201)
 *   PC2  - E-stop (active low)
 *   PC3  - HX711 applicator SCK
 *   PC4  - HX711 applicator DOUT
 *   PC5  - HX711 container SCK
 *   PC6  - HX711 container DOUT
 *   PC7  - HX711 tension SCK
 *   PC8  - HX711 tension DOUT
 *   PA15 - TIM2 CH1 (tape motor PWM)
 *   PD8-PD15 - DRV8313 IN1/2/3, EN1/2/3, nSLEEP, nRESET
 *   PC9  - DRV8313 nFAULT (input)
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include "platform/gpio.h"

/* --------------------------------------------------------------------------- 
 * Timing (deterministic control loop)
 * --------------------------------------------------------------------------- */
#define CONTROL_LOOP_PERIOD_MS      1U    /* 1 ms = 1 kHz control rate */
#define SENSOR_POLL_PERIOD_MS      10U   /* Sensor read cadence */
#define COMM_CYCLE_PERIOD_MS        1U   /* EtherCAT cycle */

/* --------------------------------------------------------------------------- 
 * I2C (VL53L1X, AS5600, ICM-42688 - shared bus)
 * Port: 0=A,1=B,2=C. Pin: 0-15.
 * --------------------------------------------------------------------------- */
#define I2C_INSTANCE               1U    /* I2C1 */
#define I2C_SCL_PORT               1U    /* GPIOB */
#define I2C_SCL_PIN                6U
#define I2C_SDA_PORT               1U
#define I2C_SDA_PIN                7U
#define I2C_SPEED_HZ               400000U

/* I2C addresses (7-bit) */
#define VL53L1X_I2C_ADDR           0x52U  /* 7-bit; datasheet (0x29 is VL53L0X) */
#define AS5600_I2C_ADDR            0x36U
#define ICM42688_I2C_ADDR          0x68U  /* or 0x69 if AD0 high */

/* --------------------------------------------------------------------------- 
 * SPI (LAN9252 EtherCAT, ICM-42688 optional)
 * --------------------------------------------------------------------------- */
#define SPI_ETHERCAT_PORT          GPIO_PORT_A
#define SPI_ETHERCAT_SCK_PIN       5U   /* PA5 */
#define SPI_ETHERCAT_MISO_PIN      6U   /* PA6 */
#define SPI_ETHERCAT_MOSI_PIN      7U   /* PA7 */
#define SPI_ETHERCAT_CS_PIN        4U   /* PA4 */
#define SPI_ETHERCAT_IRQ_PIN       8U   /* PA8 - EXTI for LAN9252 IRQ (PA0 used by ADC) */

/* --------------------------------------------------------------------------- 
 * ADC (Pressure MPX5010, Current ACS712 x2)
 * --------------------------------------------------------------------------- */
#define ADC_INSTANCE               ADC1
#define ADC_DMA_STREAM             DMA2_Stream0
#define ADC_DMA_CHANNEL            DMA_CHANNEL_0
#define ADC_PRESSURE_CHANNEL       0   /* PA0 */
#define ADC_TAPE_CURRENT_CHANNEL   1   /* PA1 - tape motor */
#define ADC_PUMP_CURRENT_CHANNEL   2   /* PA2 - pump motor */
#define ADC_NUM_CHANNELS           (2U + (PUMP_CURRENT_SENSOR_AVAILABLE ? 1U : 0U))
#define ADC_SAMPLE_COUNT           16U   /* Oversample for filtering */
#define TAPE_CURRENT_SETPOINT_MAX_A  4.0f   /* Clamp speed PID output (inner loop setpoint) */
#define PUMP_CURRENT_SETPOINT_MAX_A  3.0f   /* Clamp flow PID output (inner loop setpoint) */
#define PUMP_CURRENT_SENSOR_AVAILABLE 1      /* 0 = single-loop (flow→duty), 1 = cascaded (flow→current→duty) */

/* --------------------------------------------------------------------------- 
 * Digital GPIO - Sensors (platform-compatible: gpio_port_t + pin 0-15)
 * --------------------------------------------------------------------------- */
#define GPIO_TAPE_PRESENCE_PORT    GPIO_PORT_C
#define GPIO_TAPE_PRESENCE_PIN     0U    /* TCRT5000 output */

#define GPIO_FLOW_SENSOR_PORT      GPIO_PORT_C
#define GPIO_FLOW_SENSOR_PIN       1U    /* YF-S201 pulse - EXTI for counting */

#define GPIO_EMERGENCY_STOP_PORT   GPIO_PORT_C
#define GPIO_EMERGENCY_STOP_PIN    2U    /* External E-stop - EXTI */

/* --------------------------------------------------------------------------- 
 * HX711 (Load cells - bit-bang serial, non-blocking)
 * --------------------------------------------------------------------------- */
#define HX711_APPLICATOR_SCK_PORT  GPIOC
#define HX711_APPLICATOR_SCK_PIN   GPIO_PIN_3
#define HX711_APPLICATOR_DOUT_PORT GPIOC
#define HX711_APPLICATOR_DOUT_PIN  GPIO_PIN_4

#define HX711_CONTAINER_SCK_PORT   GPIOC
#define HX711_CONTAINER_SCK_PIN    GPIO_PIN_5
#define HX711_CONTAINER_DOUT_PORT  GPIOC
#define HX711_CONTAINER_DOUT_PIN   GPIO_PIN_6

#define HX711_TENSION_SCK_PORT     GPIOC
#define HX711_TENSION_SCK_PIN      GPIO_PIN_7
#define HX711_TENSION_DOUT_PORT    GPIOC
#define HX711_TENSION_DOUT_PIN     GPIO_PIN_8

/* --------------------------------------------------------------------------- 
 * PWM / Motor Control
 * --------------------------------------------------------------------------- */
#define GPIO_TAPE_MOTOR_IN1_PORT   GPIO_PORT_B
#define GPIO_TAPE_MOTOR_IN1_PIN    0U    /* TB6612 direction */
#define GPIO_TAPE_MOTOR_IN2_PORT   GPIO_PORT_B
#define GPIO_TAPE_MOTOR_IN2_PIN    1U
#define GPIO_TAPE_MOTOR_STBY_PORT  GPIO_PORT_B
#define GPIO_TAPE_MOTOR_STBY_PIN   2U

/* --------------------------------------------------------------------------- 
 * Solenoids (Cutter only; force = proportional pressure regulator on PB4)
 * --------------------------------------------------------------------------- */
#define GPIO_CUTTER_SOLENOID_PORT      GPIO_PORT_B
#define GPIO_CUTTER_SOLENOID_PIN       10U

/* --------------------------------------------------------------------------- 
 * DRV8313 (BLDC pump motor) - Port D
 * --------------------------------------------------------------------------- */
#define GPIO_DRV8313_IN1_PORT       GPIO_PORT_D
#define GPIO_DRV8313_IN1_PIN       8U
#define GPIO_DRV8313_IN2_PORT      GPIO_PORT_D
#define GPIO_DRV8313_IN2_PIN       9U
#define GPIO_DRV8313_IN3_PORT      GPIO_PORT_D
#define GPIO_DRV8313_IN3_PIN       10U
#define GPIO_DRV8313_EN1_PORT      GPIO_PORT_D
#define GPIO_DRV8313_EN1_PIN      11U
#define GPIO_DRV8313_EN2_PORT      GPIO_PORT_D
#define GPIO_DRV8313_EN2_PIN      12U
#define GPIO_DRV8313_EN3_PORT      GPIO_PORT_D
#define GPIO_DRV8313_EN3_PIN      13U
#define GPIO_DRV8313_NSLEEP_PORT   GPIO_PORT_D
#define GPIO_DRV8313_NSLEEP_PIN   14U
#define GPIO_DRV8313_NRESET_PORT   GPIO_PORT_D
#define GPIO_DRV8313_NRESET_PIN   15U
#define GPIO_DRV8313_NFAULT_PORT   GPIO_PORT_C
#define GPIO_DRV8313_NFAULT_PIN   9U

/* --------------------------------------------------------------------------- 
 * Control setpoints (tune per spec)
 * --------------------------------------------------------------------------- */
#define FORCE_TARGET_N             40.0f   /* 30-50 N per spec */
#define FORCE_ENGAGE_OK_RATIO      0.9f    /* Consider "reached" at 90% of target */
#define FORCE_PARAM_MIN_N          5.0f    /* RxPDO lower bound - reject invalid */
#define FORCE_PARAM_MAX_N          80.0f   /* RxPDO clamp - reject out-of-range */
#define TAPE_SPEED_TARGET_RPM      57.0f   /* ~0.15 m/s at 50mm roller */
#define TAPE_SPEED_CORNER_RPM      30.0f   /* Slower for corner approach */
#define SPEED_PARAM_MIN_RPM        1.0f    /* RxPDO lower bound - reject invalid */
#define SPEED_PARAM_MAX_RPM        120.0f  /* RxPDO clamp - reject out-of-range */
#define FLOW_PARAM_MIN_ML_MIN      1.0f    /* RxPDO lower bound - reject invalid */
#define FLOW_PARAM_MAX_ML_MIN      500.0f  /* RxPDO clamp - reject out-of-range */
#define FLOW_TARGET_ML_MIN         50.0f   /* Compound flow - tune */
#define TAPE_TENSION_TARGET_N      7.0f    /* 5-10 N */
#define TENSION_TRIM_MAX_RPM        15.0f   /* Max RPM correction from tension PID (slack/stretch) */
#define HX711_CONTAINER_SCALE      0.0000025f  /* Raw to kg for compound load cell */
#define HX711_TENSION_SCALE        0.0001f    /* Raw to N for tension load cell */
#define SYNC_FAULT_RATIO_TOL       0.4f   /* Flow/encoder ratio off by >40% = E09 */
#define SYNC_MIN_RPM               10.0f /* Below this, skip sync check */
#define WALL_DISTANCE_TARGET_MM    1.0f    /* Stand-off before engage (1 mm) */
#define WALL_DISTANCE_ENGAGE_MAX_MM  2.0f  /* Max distance to allow ENGAGE (must be within 2 mm of wall) */

/* Fault thresholds */
#define MOTOR_CURRENT_FAULT_A      5.0f
#define PRESSURE_MIN_KPA           400.0f  /* 4 bar min for pneumatics */
#define COMPOUND_EMPTY_KG          0.1f    /* Below this = empty */
#define CONTACT_LOSS_FORCE_N       5.0f    /* Force below this = loss of contact */
#define TAPE_JAM_SPEED_RPM         5.0f    /* Motor on but speed below = jam */
#define FLOW_TIMEOUT_MS            500U
#define CONTACT_LOSS_TIMEOUT_MS    200U
#define COMM_TIMEOUT_MS            100U
#define IWDG_TIMEOUT_MS            80U    /* MCU reset if any critical task stalls (50-100 ms) */

/* END state sub-phase durations (ms) */
#define END_CUT_MS                 200U
#define END_CLEANING_MS            300U
#define END_RETRACT_MS             500U

/* Proportional pressure regulator (SMC ITV2030 etc.) */
#define PRESSURE_REGULATOR_MAX_VOLTAGE  5.0f  /* Regulator expects 0-5V; PWM+RC filter, add buffer for 5V */
#define PRESSURE_RAMP_MAX_PER_SEC       2.0f  /* Max change/s for smooth ramp-down */
#define PRIMING_PRESSURE_NORMALIZED     0.6f  /* Fixed pressure during priming (no force feedback) */

#endif /* APP_CONFIG_H */
