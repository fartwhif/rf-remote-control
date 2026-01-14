#include <xc.h>
#include <stdint.h>
#include "trigger.h"

// Configuration bits
#pragma config FOSC = INTRCIO   // Internal oscillator
#pragma config WDTE = OFF       // Watchdog Timer disabled
#pragma config PWRTE = OFF      // Power-up Timer disabled
#pragma config MCLRE = OFF      // GP3/MCLR pin as input
#pragma config BOREN = OFF      // Brown-out Detect disabled
#pragma config CP = OFF         // Code Protection disabled
#pragma config CPD = OFF        // Data Code Protection disabled

#define _XTAL_FREQ 4000000UL  // 4MHz internal oscillator
#define SUB_BIT_DELAY_US 1000  // Sub-bit time for Manchester (halved to maintain ~500 bps effective)
#define QUARTER_BIT_DELAY_US 500  // offset for reading the center of the sub-bit
const uint8_t data[3] = {0x9f, 0x26, 0xd2};
uint8_t buffer[3];

void __interrupt() isr(void) {
    if (PIR1bits.TMR1IF) {
        TMR1H = 0xFC; // Preload for 1ms (64536 = 0xFC18)
        TMR1L = 0x18;
        PIR1bits.TMR1IF = 0;
        ms_counter++;
    }
}

uint8_t read_manchester_bit() {
    __delay_us(QUARTER_BIT_DELAY_US); //center on the first sub-bit
    uint8_t first = GPIObits.GP4 ? 0 : 1;//INVERTED TTL
    if (first == 1) {
        while (!GPIObits.GP4); // Wait until pin goes high
        __delay_us(SUB_BIT_DELAY_US);
        return 1;
    } else {
        while (GPIObits.GP4); // Wait for pin to go low
        __delay_us(SUB_BIT_DELAY_US);
        return 0;
    }
}

uint8_t read_manchester_byte() {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        uint8_t bit = read_manchester_bit();
        byte = (uint8_t) ((byte << 1) | bit);
    }
    return byte;
}

void main(void) {
    ANSEL = 0; // All digital
    CMCON = 0x07; // Comparator off
    ADCON0 = 0; // ADC off
    TRISIO = 0x10; // GP4 as input (1), others as output (0)
    //GPIO = 0; // Clear outputs
    GPIObits.GP2 = INITIAL_LED_STATE;

    // Timer1 setup for 1ms interrupts
    T1CON = 0b00000001; // Prescaler 1:1, Timer1 on
    TMR1H = 0xFC; // Preload
    TMR1L = 0x18;
    PIE1bits.TMR1IE = 1; // Enable Timer1 interrupt
    INTCONbits.PEIE = 1; // Enable peripheral interrupts
    INTCONbits.GIE = 1; // Enable global interrupts

    while (1) {
        // Update LED state
        update_led_state();
        // Wait for preamble: at least 3ms of GP4 high
        while (!GPIObits.GP4); // Wait for pin to go high
        uint32_t start_time = ms_counter;
        while (GPIObits.GP4); // Wait until pin goes low
        uint32_t duration = ms_counter - start_time;

        if (duration >= 3) {
            // Preamble detected, read the next 3 bytes
            for (int i = 0; i < 3; i++) {
                buffer[i] = read_manchester_byte();
            }
            // Check if buffer matches data
            if (buffer[0] == data[0] && buffer[1] == data[1] && buffer[2] == data[2]) {
                trigger_led();
                //GPIObits.GP2 = 1;
            }
            else{
                //GPIObits.GP2 = 0;
            }
        }
        // If not a valid preamble, continue looping
    }
}