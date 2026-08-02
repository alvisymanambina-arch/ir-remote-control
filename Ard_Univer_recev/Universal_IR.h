

#ifndef UNIVERSAL_IR_H
#define UNIVERSAL_IR_H

#ifdef __PCB__
  #define IS_PIC
  typedef int32  ir_u32;
  typedef int16  ir_u16;
  typedef int8   ir_u8;
#else         
  #define IS_ARDUINO
  #include <Arduino.h>
  typedef uint32_t ir_u32;
  typedef uint16_t ir_u16;
  typedef uint8_t  ir_u8;
#endif

#ifdef IS_PIC
  #define IR_SEND_PIN  PIN_C2 // Tsy maintsy C2 (PWM Hardware)
  #define IR_RECV_PIN  PIN_B4 // Pin handraisana IR
#else
  #define IR_SEND_PIN  3      // Pin 3 ho an'ny Arduino
  #define IR_RECV_PIN  4      // Pin 4 ho an'ny Arduino
#endif

// --- 3. CONFIGURATION NY RECEIVE (TIMING) ---
#define RAW_BUF_SIZE 76
#define TICK_US      50
#define TOLERANCE    25

typedef struct { 
    ir_u8  protocol; // 1=NEC, 2=SONY
    ir_u32 value; 
    ir_u8  bits; 
} decode_results;

// Variable iraisana ho an'ny Receive
ir_u16 ir_rawbuf[RAW_BUF_SIZE];
ir_u8  ir_rawlen = 0;
ir_u8  ir_rcv_state = 0; // 0:IDLE, 1:REC, 2:STOP
ir_u16 ir_timer_ticks = 0;

// --- 4. FONKSION FANDEFASANA (SEND) ---

void ir_mark(ir_u16 us, ir_u8 khz) {
#ifdef IS_PIC
    if(khz == 38) { setup_timer_2(T2_DIV_BY_1, 131, 1); } 
    else { setup_timer_2(T2_DIV_BY_1, 124, 1); }
    setup_ccp1(CCP_PWM);
    set_pwm1_duty((khz == 38) ? 65 : 62);
    delay_us(us);
#else
    ir_u32 start = micros();
    ir_u8 halfPeriod = (khz == 38) ? 13 : 12;
    while (micros() - start < us) {
        digitalWrite(IR_SEND_PIN, HIGH); delayMicroseconds(halfPeriod);
        digitalWrite(IR_SEND_PIN, LOW);  delayMicroseconds(halfPeriod);
    }
#endif
}

void ir_space(ir_u16 us) {
#ifdef IS_PIC
    setup_ccp1(CCP_OFF); 
    output_low(IR_SEND_PIN);
    delay_us(us);
#else
    digitalWrite(IR_SEND_PIN, LOW);
    delayMicroseconds(us);
#endif
}

void sendNEC(ir_u32 data) {
    ir_u8 i;
    ir_mark(9000, 38); ir_space(4500);
    for (i = 0; i < 32; i++) {
        ir_mark(560, 38);
        if (data & 0x80000000UL) ir_space(1690); else ir_space(560);
        data <<= 1;
    }
    ir_mark(560, 38); ir_space(0);
#ifdef IS_PIC
    setup_ccp1(CCP_OFF); 
#endif
}

void sendSony(ir_u32 data, ir_u8 nbits) {
    ir_u8 i;
    ir_mark(2400, 40); ir_space(600);
    for (i = 0; i < nbits; i++) {
        if (data & 0x00000001UL) ir_mark(1200, 40); else ir_mark(600, 40);
        ir_space(600);
        data >>= 1;
    }
#ifdef IS_PIC
    setup_ccp1(CCP_OFF);
#endif
}

// --- 5. FONKSION FANDRAISANA (RECEIVE) ---

ir_u8 ir_match(ir_u16 measured_ticks, ir_u16 desired_us) {
    ir_u32 us = (ir_u32)measured_ticks * TICK_US;
    ir_u32 m = (ir_u32)desired_us * TOLERANCE / 100;
    return (us >= (desired_us - m) && us <= (desired_us + m));
}

ir_u8 decodeIR(decode_results *res) {
    ir_u8 p = 1; ir_u32 d = 0; ir_u8 i;
    
    // Protokola NEC
    if (ir_match(ir_rawbuf[p], 9000)) {
        p++; if (ir_match(ir_rawbuf[p], 4500)) {
            p++; for (i=0; i<32; i++) {
                p++; 
                if (ir_match(ir_rawbuf[p], 1690)) d = (d << 1) | 1; 
                else d <<= 1;
                p++;
            }
            res->protocol = 1; res->value = d; res->bits = 32; return 1;
        }
    }
    
    // Protokola SONY
    d = 0; p = 1;
    if (ir_match(ir_rawbuf[p], 2400)) {
        p++; for (i=0; i<12; i++) {
            if (!ir_match(ir_rawbuf[p], 600)) return 0;
            p++; 
            if (ir_match(ir_rawbuf[p], 1200)) d |= (1UL << i);
            p++;
        }
        res->protocol = 2; res->value = d; res->bits = 12; return 1;
    }
    return 0;
}

#endif