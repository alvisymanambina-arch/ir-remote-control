#ifndef UNIVERSAL_IR_H
#define UNIVERSAL_IR_H

// --- 1. DETECTION NY COMPILER (PIC vs ARDUINO) ---
#if defined(__PCH__) || defined(__PCM__) || defined(__PCB__)
  #define IS_PIC
  // Karazana variable ho an'ny PIC (CCS C)
  typedef unsigned int8  ir_u8;
  typedef unsigned int16 ir_u16;
  typedef unsigned int32 ir_u32;
#else
  #define IS_ARDUINO
  #include <Arduino.h>
  // Karazana variable ho an'ny Arduino
  typedef uint8_t  ir_u8;
  typedef uint16_t ir_u16;
  typedef uint32_t ir_u32;
#endif

// --- 2. CONFIGURATION NY PIN (Raha tsy mbola voafaritra) ---
#ifdef IS_PIC
  #ifndef IR_SEND_PIN
    #define IR_SEND_PIN  PIN_C2
  #endif
  #ifndef IR_RECV_PIN
    #define IR_RECV_PIN  PIN_B5
  #endif
#else
  #ifndef IR_SEND_PIN
    #define IR_SEND_PIN  3
  #endif
  #ifndef IR_RECV_PIN
    #define IR_RECV_PIN  4
  #endif
#endif

// --- 3. TIMING & PROTOCOL CONSTANTS ---
#ifndef RAW_BUF_SIZE
  #define RAW_BUF_SIZE 76
#endif
#ifndef TICK_US
  #define TICK_US      50
#endif
#ifndef TOLERANCE
  #define TOLERANCE    25
#endif

#ifndef NEC
  #define NEC 1
#endif
#ifndef SONY
  #define SONY 2
#endif

typedef struct { 
    ir_u8  protocol; 
    ir_u32 value; 
    ir_u8  bits; 
} decode_results;

// Variables ho an'ny Receive
#ifndef IR_GLOBAL_VARS
#define IR_GLOBAL_VARS
ir_u8  ir_rawbuf[RAW_BUF_SIZE];
ir_u8  ir_rawlen = 0;
ir_u8  ir_rcv_state = 0; 
ir_u16 ir_timer_ticks = 0;
#endif

// --- 4. FONKSION FANDEFASANA (SEND) ---

void ir_mark(ir_u16 us, ir_u8 khz) {
#ifdef IS_PIC
    if(khz == 38) { setup_timer_2(T2_DIV_BY_1, 131, 1); } 
    else { setup_timer_2(T2_DIV_BY_1, 124, 1); }
    setup_ccp1(CCP_PWM);
    set_pwm1_duty((khz == 38) ? 65 : 62);
    delay_us(us);
#else
    uint32_t start = micros();
    uint8_t hp = (khz == 38) ? 13 : 12;
    while (micros() - start < us) {
        digitalWrite(IR_SEND_PIN, HIGH); delayMicroseconds(hp);
        digitalWrite(IR_SEND_PIN, LOW);  delayMicroseconds(hp);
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
        if (data & 0x01) ir_mark(1200, 40); else ir_mark(600, 40);
        ir_space(600);
        data >>= 1;
    }
#ifdef IS_PIC
    setup_ccp1(CCP_OFF);
#endif
}

// --- 5. FONKSION FANDRAISANA (RECEIVE) ---

ir_u8 ir_match(ir_u8 measured_ticks, ir_u16 desired_us) {
    ir_u32 us = (ir_u32)measured_ticks * TICK_US;
    ir_u32 m = (ir_u32)desired_us * TOLERANCE / 100;
    return (us >= (desired_us - m) && us <= (desired_us + m));
}

ir_u8 decodeIR(decode_results *res) {
    ir_u8 p = 1; ir_u32 d = 0; ir_u8 i;
    if (ir_match(ir_rawbuf[p], 9000)) { // NEC
        p++; if (ir_match(ir_rawbuf[p], 4500)) {
            p++; for (i=0; i<32; i++) {
                p++; if (ir_match(ir_rawbuf[p], 1690)) d = (d<<1)|1; else d <<= 1;
                p++;
            }
            res->protocol = NEC; res->value = d; res->bits = 32; return 1;
        }
    }
    d = 0; p = 1; // SONY
    if (ir_match(ir_rawbuf[p], 2400)) {
        p++; for (i=0; i<12; i++) {
            if (!ir_match(ir_rawbuf[p], 600)) return 0;
            p++; if (ir_match(ir_rawbuf[p], 1200)) d |= (1UL << i);
            p++;
        }
        res->protocol = SONY; res->value = d; res->bits = 12; return 1;
    }
    return 0;
}

#endif
