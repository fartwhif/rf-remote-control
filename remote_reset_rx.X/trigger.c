/*
 * File:   trigger.c
 * Author: User
 *
 * Created on January 12, 2026, 10:41 AM
 */


#include <xc.h>
#include "trigger.h"
volatile uint32_t ms_counter = 0;
uint8_t state = 0; // 0: IDLE (can trigger), 1: LED OFF (1s), 2: REFRACTORY (2s)
uint32_t start_time = 0;

void update_led_state(void) {
    if (state == 1 && (ms_counter - start_time) >= LED_DURATION) {
        GPIObits.GP2 = INITIAL_LED_STATE;
        start_time = ms_counter;
        state = 2;
    }
    if (state == 2 && (ms_counter - start_time) >= TRIGGER_DURATION) {
        state = 0;
    }
}

void trigger_led(void) {
    if (state == 0) {
        GPIObits.GP2 = TRIGGERED_LED_STATE;
        start_time = ms_counter;
        state = 1;
    }
}
