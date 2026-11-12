// osc[AV]lab QuantiZer TEST 3: LEDs en cadena + rampa en la salida + indice de tecla
// Mapa sacado del firmware oficial v1R3D. Sin interrupciones.
#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(a))
#define ANSELA R(0xBF886000)
#define TRISA  R(0xBF886010)
#define ANSELB R(0xBF886100)
#define TRISB  R(0xBF886110)
#define PORTB  R(0xBF886120)
#define LATB   R(0xBF886130)
#define ANSELC R(0xBF886200)
#define TRISC  R(0xBF886210)
#define PORTC  R(0xBF886220)
#define LATC   R(0xBF886230)
#define SPI2CON  R(0xBF805A00)
#define SPI2STAT R(0xBF805A10)
#define SPI2BUF  R(0xBF805A20)
#define SPI2BRG  R(0xBF805A30)
#define RPC8R  R(0xBF80FB8C)
#define WDTCONSET R(0xBF800008)

static inline void bit(volatile uint32_t *r, int b, int v) { if (v) *r |= (1u << b); else *r &= ~(1u << b); }
static void delay(uint32_t n) { while (n--) __asm__ volatile("nop"); }
static void wdt(void) { WDTCONSET = 1; }

// ---- LEDs: 5 grupos x 9 bits (dato RB3, reloj RB4, direccion RB0/RB1/RB7)
static uint8_t led[45];
static void leds_show(void) {
  for (int g = 0; g < 5; g++) {
    bit(&LATB, 0, 1); bit(&LATB, 1, 1); bit(&LATB, 7, 1);
    for (int i = 8; i >= 0; i--) {   // mismo orden que el original (del indice alto al bajo)
      bit(&LATB, 4, 0);
      bit(&LATB, 3, led[g * 9 + i]);
      bit(&LATB, 4, 1);
    }
    bit(&LATB, 0, g & 1); bit(&LATB, 1, (g >> 1) & 1); bit(&LATB, 7, (g >> 2) & 1);
  }
}

// ---- DAC: SPI2, CS = RC9, palabra 0x3000 | 12 bits
static void dac(uint16_t v) {
  bit(&LATC, 9, 0); delay(20);
  SPI2BUF = 0x3000 | (v & 0x0FFF);
  while (SPI2STAT & 0x800) {}
  delay(20); bit(&LATC, 9, 1);
}

// ---- teclas: 8 filas (RB11, RB10, RC2) x 3 lineas (RC5, RC6, RB2)
static uint8_t keys[24];
static void keys_read(void) {
  for (int r = 0; r < 8; r++) {
    bit(&LATB, 11, r & 1); bit(&LATB, 10, (r >> 1) & 1); bit(&LATC, 2, (r >> 2) & 1);
    delay(200);
    keys[r * 3 + 0] = (PORTC >> 5) & 1;
    keys[r * 3 + 1] = (PORTC >> 6) & 1;
    keys[r * 3 + 2] = (PORTB >> 2) & 1;
  }
}

int main(void) {
  // apagar lo que el cargador USB deja encendido (igual que el original)
  R(0xBF807000) &= ~(1u<<15);   // PMCON (puerto paralelo)
  R(0xBF80A200) &= ~(1u<<15);   // CTMUCON
  R(0xBF80A000) &= ~(1u<<15);   // CM1CON
  R(0xBF80A010) &= ~(1u<<15);   // CM2CON
  R(0xBF80A020) &= ~(1u<<15);   // CM3CON
  R(0xBF809000) &= ~(1u<<15);   // AD1CON1
  R(0xBF802600) &= ~(1u<<15);   // IC4CON
  R(0xBF885250) = 0;            // U1CON: USB fuera
  R(0xBF885080) &= ~1u;         // U1PWRC: USB apagado (libera RB10/RB11)
  R(0xBF881060) = 0; R(0xBF881070) = 0;  // IEC0/IEC1: sin interrupciones
  ANSELA = 0; ANSELB = 0; ANSELC = 0;
  // entradas como el original
  TRISA |= (1<<0)|(1<<1)|(1<<4)|(1<<7)|(1<<8)|(1<<9)|(1<<10);
  TRISC |= (1<<0)|(1<<3)|(1<<4)|(1<<5)|(1<<6);
  TRISB |= (1<<2)|(1<<9);
  // salidas
  LATC |= (1<<9)|(1<<7)|(1<<1);       // CS del DAC, ADC y memoria en reposo (alto)
  TRISB &= ~((1<<0)|(1<<1)|(1<<3)|(1<<4)|(1<<7)|(1<<10)|(1<<11)|(1<<13));
  TRISC &= ~((1<<1)|(1<<2)|(1<<7)|(1<<9));
  LATB &= ~(1<<13);                   // como el original
  // SPI2 -> DAC, igual que el original
  RPC8R = 4;                           // SDO2 en RC8
  SPI2CON = 0;
  SPI2BRG = 4;
  SPI2CON = (1u<<10) | (1u<<5) | (1u<<4);
  SPI2CON |= (1u<<15);

  uint8_t base[24];
  keys_read();
  for (int i = 0; i < 24; i++) base[i] = keys[i];

  int pos = 0, t = 0;
  for (;;) {
    wdt();
    keys_read();
    int pressed = -1;
    for (int i = 0; i < 24; i++) if (keys[i] == 0) { pressed = i; break; }   // activo en bajo, como el original
    for (int i = 0; i < 45; i++) led[i] = 0;
    if (pressed >= 0) {
      // MODO TECLA: se encienden (indice+1) LEDs y la salida da indice x ~1 semitono
      led[pressed] = 1;   // un solo LED: el de la posicion = indice de la tecla
      dac((uint16_t)(pressed * 34));
    } else {
      // MODO CADENA: un LED recorre los 45 bits; la salida sube en escalera
      led[pos] = 1;
      dac((uint16_t)(pos * 90));
      if (++t >= 40) { t = 0; pos = (pos + 1) % 45; }
    }
    leds_show();
    delay(20000);
  }
}
