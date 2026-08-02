#include <mainP.h>
#include "Universal_IR.h"

// IR_RECV_PIN is already defined in Universal_IR.h as PIN_B4
#define IR_RECV_PIN  PIN_B5
#define LED_PIN     PIN_A1

void setup() {
  pinMode(IR_RECV_PIN, IINPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, 0);
}

void loop() {
  decode_results res;

  if (digitalRead(IR_RECV_PIN) == 0) {

    digitalWrite(LED_PIN, 1);   

    u8 dur;
    ir_rawlen = 0;

    while (ir_rawlen < RAW_BUF_SIZE) {
      u32 start = micros();
      u8 initial_state = digitalRead(IR_RECV_PIN);

      while (digitalRead(IR_RECV_PIN) == initial_state) {
        if (micros() - start > 30000)
          goto process;
      }

      dur = (micros() - start) / TICK_US;
      ir_rawbuf[ir_rawlen++] = dur;
    }

process:
    if (decodeIR(&res)) {
      for (byte i = 0; i < 3; i++) {
        digitalWrite(LED_PIN, 1);
        delay(100);
        digitalWrite(LED_PIN, 0);
        delay(100);
      }
    }

    digitalWrite(LED_PIN, 0);
    delay(500);
  }
}


//!

//!#define LED_PIN     PIN_A1
//!void setup(){
//!pinMode(LED_PIN,OUTPUT);
//!}
//!void loop(){
//!digitalWrite(LED_PIN,1);
//!delay(100);
//!digitalWrite(LED_PIN,0);
//!delay(100);
//!}
//!
