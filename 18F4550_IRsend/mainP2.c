#include <mainP2.h>
#include "Universal_IR.h"

// ============================================================
// Fonction mpanampy ho an'ny CCS C (PIC) ihany
// (Tsy compile ao Arduino IDE)
// ============================================================

  
#ifdef IS_PIC

char cmd[40];

void serial_readln() {
   int8 i = 0;
   while (i < 39) {
      char c;
      while (!kbhit());
      c = getc();
      if (c == '\n' || c == '\r') break;
      cmd[i++] = c;
   }
   cmd[i] = '\0';
}

void str_trim(char *s) {
   int8 start=0, end=0, i=0, j;
   while (s[i]) i++; end = i;
   while (start<end && s[start]==' ') start++;
   while (end>start && s[end-1]==' ') end--;
   for (i=start, j=0; i<end; i++) s[j++] = s[i];
   s[j] = '\0';
}

u32 hex2u32(char *s) {
   u32 r = 0; int8 i = 0;
   while (s[i] && s[i] != ' ') {
      char c = s[i]; r <<= 4;
      if (c >= '0' && c <= '9') r |= (c - '0');
      else if (c >= 'A' && c <= 'F') r |= (c - 'A' + 10);
      else if (c >= 'a' && c <= 'f') r |= (c - 'a' + 10);
      else break;
      i++;
   }
   return r;
}

#endif

// ============================================================
// VERSION ARDUINO IDE (Serial, String)
// ============================================================
#ifndef IS_PIC






    #define IR_SEND_PIN  PIN_C2
void setup() {
//!  Serial.begin(115200);
  pinMode(IR_SEND_PIN, OUTPUT);
}

void loop() {
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    data.trim();

    if (data.length() > 0) {
      if (data.startsWith("NEC:")) {
        uint32_t code = strtoul(data.substring(4).c_str(), NULL, 16);
        sendNEC(code);
      }
      else if (data.startsWith("SONY:")) {
        uint32_t code = strtoul(data.substring(5).c_str(), NULL, 16);
        sendSony(code, 12);
      }
    }
  }
}





// ============================================================
// VERSION CCS C (PIC) — kbhit
// ============================================================
#else

void setup() {
  pinMode(IR_SEND_PIN, OUTPUT);
}

void loop() {
  if (kbhit()) {
    serial_readln();
    str_trim(cmd);

    if (cmd[0] != '\0') {
      // Aporaho tsirairay ny caractère (madio @ CCS C: tsy misy pointer-na string literal)
      if (cmd[0]=='N' && cmd[1]=='E' && cmd[2]=='C' && cmd[3]==':') {
        u32 val = hex2u32(&cmd[4]);
        sendNEC(val);
      }
      else if (cmd[0]=='S' && cmd[1]=='O' && cmd[2]=='N' && cmd[3]=='Y' && cmd[4]==':') {
        u32 val = hex2u32(&cmd[5]);
        sendSony(val, 12);
      }
    }
  }
}

#endif


