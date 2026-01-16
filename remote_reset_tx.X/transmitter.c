#include <xc.h>
#include <stdint.h>

// Configuration bits
#pragma config FOSC = INTRCIO   // Internal oscillator
#pragma config WDTE = ON        // Watchdog Timer enabled
#pragma config PWRTE = OFF      // Power-up Timer disabled
#pragma config MCLRE = OFF      // GP3/MCLR pin as input
#pragma config BOREN = ON       // Brown-out Detect enabled
#pragma config CP = OFF         // Code Protection disabled
#pragma config CPD = OFF        // Data Code Protection disabled

#define _XTAL_FREQ 4000000UL    // 4MHz internal oscillator
#define SUB_BIT_DELAY_US 1000   // Sub-bit time for Manchester (halved to maintain ~500 bps effective)
#define PREAMBLE_DURATION_US 3500     // the preamble, also helps troubleshoot

// for a receiver's amplified (and inverted) TTL the first bit needs to be a one.
// it helps troubleshoot if last is a zero
const uint8_t data[3] = {0x9f, 0x26, 0xd2};

// Define pins
#define KEY_PIN       0  // GP0 for keypress input (active low)
#define DATA_PIN      1  // GP1 for data output to radio
#define RADIO_PWR_PIN 2  // GP2 for radio power control
#define LED_PIN       4  // GP4 for LED output

void send_bit(uint8_t bit) {
    GPIObits.GP1 = bit;
    __delay_us(SUB_BIT_DELAY_US);
}

void send_manchester_bit(uint8_t bit) {
    if (bit) {
        send_bit(1); // High-low for 1
        send_bit(0);
    } else {
        send_bit(0); // Low-high for 0
        send_bit(1);
    }
}

void send_manchester_byte(uint8_t byte) {
    for (int i = 7; i >= 0; i--) {
        send_manchester_bit((byte >> i) & 1);
    }
}

void main(void) {
    ANSEL = 0;      // Digital I/O
    CMCON = 0x07;   // Comparator off
    TRISIO = 0x29;  // GP0 in, GP1 out (data), GP2 out (radio pwr), GP3 in, GP4 out (LED), GP5 in
    GPIO = 0;       // Clear outputs

    // Enable weak pull-ups (GPPU = 0)
    OPTION_REG &= 0x7F;

    // Set up interrupt-on-change for key pin (GP0)
    IOC = (1 << KEY_PIN);  // Enable IOC for GP0
    GPIF = 0;              // Clear GPIO interrupt flag
    GPIE = 1;              // Enable GPIO interrupt
    GIE = 1;               // Enable global interrupts

    while (1) {
        // Clear flag before sleep to avoid immediate wake if flag was set
        GPIF = 0;
        SLEEP();  // Enter sleep mode, wake on keypress (GPIO change)

        // Clear interrupt flag after wake
        GPIF = 0;

        __delay_ms(20);  // Debounce
        if (GPIObits.GP0 == 1) { continue; }  // Skip if key released

        // Set DATA_PIN as output before powering up
        TRISIO &= ~(1 << DATA_PIN);

        // Power up radio (set GP2 high to turn on MOSFET)
        GPIO |= (1 << RADIO_PWR_PIN);

        // Turn on LED
        GPIO |= (1 << LED_PIN);

        CLRWDT();  // Clear WDT

        // Transmit repeatedly for approximately 1 second (~20 iterations)
        for (int repeat = 0; repeat < 20; repeat++) {
            for (int d = 0; d < 3; d++) {
                send_manchester_byte(data[d]);
            }
            GPIObits.GP1 = 0;
            __delay_us(PREAMBLE_DURATION_US);
        }

        // Power down radio (set GP2 low to turn off MOSFET)
        GPIO &= ~(1 << RADIO_PWR_PIN);

        // Turn off LED
        GPIO &= ~(1 << LED_PIN);

        // Tristate DATA_PIN to prevent parasitic paths
        GPIObits.GP1 = 0;  // Ensure low before tristate
        TRISIO |= (1 << DATA_PIN);
    }
}