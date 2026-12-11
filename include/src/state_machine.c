
#include "state_machine.h"

void sm_init(StateMachine *sm, uint32_t now_ms)
{
    if (sm == NULL) {
        return;
    }

    sm->state = STATE_MONITORING;
    sm->state_start_ms = now_ms;

    sm->jerking_start_ms = 0;
    sm->fall_start_ms = 0;

    sm->jerking_timer_active = false;
    sm->fall_timer_active = false;
}

static void reset_detection_timers(StateMachine *sm)
{
    sm->jerking_timer_active = false;
    sm->fall_timer_active = false;
}

SystemAction sm_update(
    StateMachine *sm,
    const SensorInput *input,
    uint32_t now_ms)
{
    if (sm == NULL || input == NULL) {
        return ACTION_NONE;
    }

    // Invalid sensor data: do not make a movement decision.
    if (!input->sensor_valid) {
        sm->state = STATE_SENSOR_FAULT;
        sm->state_start_ms = now_ms;
        reset_detection_timers(sm);
        return ACTION_LOG_EVENT;
    }

    // Recover from sensor fault when valid data returns.
    if (sm->state == STATE_SENSOR_FAULT) {
        sm->state = STATE_MONITORING;
        sm->state_start_ms = now_ms;
        return ACTION_LOG_EVENT;
    }

    switch (sm->state) {

        case STATE_MONITORING:

            // P0: sustained rhythmic jerking.
            if (input->strong_rhythmic_jerking) {
                if (!sm->jerking_timer_active) {
                    sm->jerking_timer_active = true;
                    sm->jerking_start_ms = now_ms;
                }

                if ((uint32_t)(now_ms - sm->jerking_start_ms)
                    >= P0_THRESHOLD_MS) {

                    sm->state = STATE_P0_ALERT;
                    sm->state_start_ms = now_ms;
                    reset_detection_timers();

                    return ACTION_ALERT |
                           ACTION_LOG_EVENT |
                           ACTION_NOTIFY_CAREGIVER;
                }
            } else {
                sm->jerking_timer_active = false;
            }

            // P1: suspected fall without P0 pattern.
            if (input->suspected_fall) {
                if (!sm->fall_timer_active) {
                    sm->fall_timer_active = true;
                    sm->fall_start_ms = now_ms;
                }

                if ((uint32_t)(now_ms - sm->fall_start_ms)
                    >= P1_THRESHOLD_MS) {

                    sm->state = STATE_P1_CHECK;
                    sm->state_start_ms = now_ms;
                    sm->fall_timer_active = false;

                    return ACTION_PHONE_CHECK |
                           ACTION_LOG_EVENT;
                }
            } else {
                sm->fall_timer_active = false;
            }

            // P2: brief movement is logged only.
            if (input->brief_movement) {
                return ACTION_LOG_EVENT;
            }

            return ACTION_NONE;

        case STATE_P0_ALERT:
            // Keep the alert active until the system is reset
            // or a higher-level controller handles the event.
            return ACTION_ALERT;

        case STATE_P1_CHECK:

            // User confirms they are okay.
            if (input->user_ok) {
                sm->state = STATE_MONITORING;
                sm->state_start_ms = now_ms;
                reset_detection_timers();
                return ACTION_LOG_EVENT;
            }

            // No response: notify caregiver for human review.
            if ((uint32_t)(now_ms - sm->state_start_ms)
                >= P1_RESPONSE_TIMEOUT) {

                sm->state = STATE_P0_ALERT;
                sm->state_start_ms = now_ms;

                return ACTION_ALERT |
                       ACTION_NOTIFY_CAREGIVER |
                       ACTION_LOG_EVENT;
            }

            return ACTION_PHONE_CHECK;

        case STATE_P2_LOG:
            sm->state = STATE_MONITORING;
            sm->state_start_ms = now_ms;
            return ACTION_LOG_EVENT;

        case STATE_SENSOR_FAULT:
        default:
            return ACTION_LOG_EVENT;
    }
}

