
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// System states
typedef enum {
    STATE_MONITORING,
    STATE_P0_ALERT,
    STATE_P1_CHECK,
    STATE_P2_LOG,
    STATE_SENSOR_FAULT
} SystemState;

// Sensor information after signal processing
typedef struct {
    bool strong_rhythmic_jerking;
    bool suspected_fall;
    bool brief_movement;
    bool user_ok;
    bool sensor_valid;
} SensorInput;

// Actions requested by the state machine
typedef enum {
    ACTION_NONE          = 0,
    ACTION_ALERT         = 1 << 0,
    ACTION_PHONE_CHECK   = 1 << 1,
    ACTION_LOG_EVENT     = 1 << 2,
    ACTION_NOTIFY_CAREGIVER = 1 << 3
} SystemAction;

// State machine data
typedef struct {
    SystemState state;
    uint32_t state_start_ms;
    uint32_t jerking_start_ms;
    uint32_t fall_start_ms;
    bool jerking_timer_active;
    bool fall_timer_active;
} StateMachine;

// Timing settings (milliseconds)
#define P0_THRESHOLD_MS       30000UL
#define P1_THRESHOLD_MS       15000UL
#define P1_RESPONSE_TIMEOUT   15000UL
#define REVIEW_TIMEOUT_MS     300000UL

void sm_init(StateMachine *sm, uint32_t now_ms);

SystemAction sm_update(
    StateMachine *sm,
    const SensorInput *input,
    uint32_t now_ms
);

#ifdef __cplusplus
}
#endif

#endif

