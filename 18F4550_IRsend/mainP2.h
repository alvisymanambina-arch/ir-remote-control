#include <18F4550.h>
#device ADC=10
#use delay(crystal=20MHz)






#define map(value, inMIN, inMAX, outMIN, outMAX)  ((value - inMIN)*(outMAX - outMIN)
#define IINPUT                        0
#define OUTPUT                        1
#define INPUT_PULLUP                  2

#define LSBFIRST                      0
#define MSBFIRST                      1

#define LOW                           0
#define HIGH                          1




#define int8_t                        char
#define int16_t                       int16 long
#define int32_t                       int32 long long
#define uint8_t                       unsigned int8_t
#define uint16_t                      unsigned int16_t
#define uint32_t                      unsigned int32_t
#define bool                          int1

#define lowByte(w)                    ((uint8_t) ((w) & 0xff))
#define highByte(w)                   (uint8_t) ((w) >> 8))

#define bit(i)                        (1<<i)
#define bitRead(x,bit)                ((x >> bit) & 0x01)
#define bitClear                      bit_clear
#define bitSet                        bit_set
#define bitWrite(x, bit,bitvalue)     ((bitvalue) ? bit_set(x, bit) : bit_clear(s, bit))

#define delay                         delay_ms
#define delayMicroseconds             delay_us

#define digitalRead(I)             input(I)
#define micros()                     get_ticks_us()
#define duration                     ir_rawbuf[ir_rawlen]
#define digitalWrite(i, status)    output_bit(i, status)                          



#define SerialAvailable()             kbhit()
#define SerialRead()                  getc()




#fuses HS ,NOWDT , NOPUT , NOLVP 
#use rs232(baud=115200, xmit=Pin_C6, rcv=PIN_C7, stream=          DEBUG)

 

// Short type aliases for convenience
#define u8                            unsigned int8
#define u16                           unsigned int16
#define u32                           unsigned int32

void setup();
void loop();
void lcd_init();
void lcd_command(unsigned int8_t cmd);
void lcd_pulse(uint8_t data);
void start();
void stop();
void write(uint8_t data);
void lcd_print( char* str);
void initADC();
float analogRead(int pin);
// Timer1 based micros() for CCS C
unsigned int32 timer1_overflow_count = 0;
#int_TIMER1
void timer1_isr() {
   timer1_overflow_count++;
}

unsigned int32 get_ticks_us() {
   unsigned int32 us;
   unsigned int16 t1_val;
   // Timer1 runs at Fosc/4 = 5MHz, each tick = 0.2us
   // For simplicity: 1 tick = 1us with prescaler
   t1_val = get_timer1();
   us = (timer1_overflow_count * 65536UL) + t1_val;
   return us;
}

void main(){
   setup_timer_1(T1_INTERNAL | T1_DIV_BY_4);
   enable_interrupts(INT_TIMER1);
   enable_interrupts(GLOBAL);
   setup();
   while (TRUE){loop();}
}



void pinMode(int16 pin,int state){
int16 bit;
   if(pin>=PIN_A0 && pin<=PIN_A5){
   bit = get_tris_a();
    if(state==1){
      bit |=(1<<(pin-PIN_A0));
    }else{
      bit &= ~(1<<(pin-PIN_A0));
    }
    set_tris_a(bit);
   }
int16 bat;
   if(pin>=PIN_B0 && pin<=PIN_B7){
   bat = get_tris_b();
   if(state==1){
      bat |=(1<<(pin-PIN_B0));
   }else{
      bat &= ~(1<<(pin-PIN_B0));
   }
   set_tris_b(bat);
   }
int16 bet;
   if(pin>=PIN_C0 && pin<=PIN_C7){
   bet = get_tris_c();
   if(state==1){
      bet |=(1<<(pin-PIN_C0));
   }else{
      bet &= ~(1<<(pin-PIN_C0));
   }
   set_tris_c(bet);
   }


}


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

#ifndef IS_PIC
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



