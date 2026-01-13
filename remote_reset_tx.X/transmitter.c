#include <xc.h>
#include <stdint.h>

// Configuration bits
#pragma config FOSC = INTRCIO   // Internal oscillator
#pragma config WDTE = OFF       // Watchdog Timer disabled
#pragma config PWRTE = OFF      // Power-up Timer disabled
#pragma config MCLRE = OFF      // GP3/MCLR pin as input
#pragma config BOREN = OFF      // Brown-out Detect disabled
#pragma config CP = OFF         // Code Protection disabled
#pragma config CPD = OFF        // Data Code Protection disabled

#define _XTAL_FREQ 4000000UL    // 4MHz internal oscillator
#define SUB_BIT_DELAY_US 1000   // Sub-bit time for Manchester (halved to maintain ~500 bps effective)
#define PREAMBLE_DURATION_US 3500     // the preamble, also helps troubleshoot

// for a receiver's amplified (and inverted) TTL the first bit needs to be a one.
// it helps troubleshoot if last is a zero
const uint8_t data[3] = {0x9f, 0x26, 0xd2};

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
    ANSEL = 0; // Digital I/O
    CMCON = 0x07; // Comparator off
    TRISIO = 0x3D; // GP1 as output (0), others as input (1)
    GPIO = 0; // Clear outputs

    while (1) {
        for (int d = 0; d < 3; d++) {
            send_manchester_byte(data[d]);
        }
        GPIObits.GP1 = 0;
        __delay_us(PREAMBLE_DURATION_US);
    }
}