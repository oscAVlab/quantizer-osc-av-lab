// osc[AV]lab QuantiZer - multimodo v0.2.2 (Cuantizador+ / Turing / Variaciones)
// Mapa de hardware sacado del firmware oficial v1R3D (ver mapa-hardware.md).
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
#define SPI1CON  R(0xBF805800)
#define SPI1STAT R(0xBF805810)
#define SPI1BUF  R(0xBF805820)
#define SPI1BRG  R(0xBF805830)
#define SPI2CON  R(0xBF805A00)
#define SPI2STAT R(0xBF805A10)
#define SPI2BUF  R(0xBF805A20)
#define SPI2BRG  R(0xBF805A30)
#define SDI1R  R(0xBF80FA84)
#define RPB8R  R(0xBF80FB4C)
#define RPC8R  R(0xBF80FB8C)
#define WDTCONSET R(0xBF800008)

static inline void bit(volatile uint32_t *r, int b, int v) { if (v) *r |= (1u << b); else *r &= ~(1u << b); }
static void delay(uint32_t n) { while (n--) __asm__ volatile("nop"); }

// ---------------- LEDs: 5 grupos x 8 bits (verificado con el original, 0x9D00D228)
// dato RB3, reloj RB4 (subida), dirección de grupo RB0/RB1/RB7 (7 = reposo)
// 0-7 y 16-19: nota actual (B..E, Eb..C)  ·  8-15 y 24-27: notas de la escala
// 32-36: octava de la nota actual en el original (aquí: modo)
static uint8_t led[40];
static const uint8_t LED_GREEN[12] = {27, 26, 25, 24, 15, 14, 13, 12, 11, 10, 9, 8};   // escala, C..B
static const uint8_t LED_RED[12]   = {19, 18, 17, 16, 7, 6, 5, 4, 3, 2, 1, 0};          // nota actual
static void leds_show(void) {
  for (int g = 0; g < 5; g++) {
    bit(&LATB, 0, 1); bit(&LATB, 1, 1); bit(&LATB, 7, 1);
    for (int i = 7; i >= 0; i--) {
      bit(&LATB, 4, 0);
      bit(&LATB, 3, led[g * 8 + i]);
      bit(&LATB, 4, 1);
    }
    bit(&LATB, 0, g & 1); bit(&LATB, 1, (g >> 1) & 1); bit(&LATB, 7, (g >> 2) & 1);
  }
}

// ---------------- DAC 14 bits por SPI2 (CS RC9). 273 pasos = 1 semitono, 0-5 V
static void dac(uint32_t v) {
  if (v > 16383) v = 16383;
  bit(&LATC, 9, 0); delay(10);
  SPI2BUF = v;
  while (SPI2STAT & 0x800) {}
  delay(10); bit(&LATC, 9, 1);
}

// ---------------- ADC externo por SPI1 (CS RC7). ch0 Note CV, ch1 Scale CV, ch2 slider
static uint16_t spi1(uint16_t w) {
  SPI1BUF = w;
  while (!(SPI1STAT & 1)) {}
  return (uint16_t)SPI1BUF;
}
static uint16_t adc_read(int ch) {
  bit(&LATC, 7, 0); spi1(0x8030 | (ch << 10)); bit(&LATC, 7, 1);
  delay(50);
  bit(&LATC, 7, 0); uint16_t v = spi1(0); bit(&LATC, 7, 1);
  return v;
}

// ---------------- teclas: fila (RB11,RB10,RC2) x linea (RB2 / RC6 / RC5), activo en bajo
// Notas: C..G = linea RB2 filas 0-7; G#..B = linea RC6 filas 0-3. El resto son botones.
static uint8_t raw[24];
static void keys_read(void) {
  for (int r = 0; r < 8; r++) {
    bit(&LATB, 11, r & 1); bit(&LATB, 10, (r >> 1) & 1); bit(&LATC, 2, (r >> 2) & 1);
    delay(60);
    raw[r]      = !((PORTB >> 2) & 1);
    raw[8 + r]  = !((PORTC >> 6) & 1);
    raw[16 + r] = !((PORTC >> 5) & 1);
  }
}


static uint32_t rng;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static inline uint32_t now(void) { uint32_t c; __asm__ volatile("mfc0 %0, $9" : "=r"(c)); return c; }
#define MS(x) ((uint32_t)(x) * 20000u)   // contador del núcleo ~20 MHz (estimado)

// escalas: 12 ranuras elegidas por Scale CV. 1 = permitida, 2 = preferida
static uint8_t scl[13][12];
static int slot = 0;

// lista de notas (semitonos 0..71) permitidas, con su peso
static int build_list(int *list, uint8_t *pref) {
  int n = 0;
  for (int o = 0; o < 6; o++)
    for (int k = 0; k < 12; k++)
      if (scl[slot][k]) { list[n] = o * 12 + k; pref[n] = (scl[slot][k] == 2); n++; }
  return n;
}
// cuantiza un valor en "pasos de ADC" (136 = 1 semitono) a la nota permitida más cercana,
// las preferidas atraen ~0.6 semitonos más
static int quantize(int x, int *list, uint8_t *pref, int n, int *idx) {
  int best = 0, bs = 1 << 30;
  for (int i = 0; i < n; i++) {
    int d = x - list[i] * 136; if (d < 0) d = -d;
    if (pref[i]) d -= 82;
    if (d < bs) { bs = d; best = i; }
  }
  if (idx) *idx = best;
  return list[best];
}

int main(void) {

  // apagar lo que deja el cargador USB
  R(0xBF807000) &= ~(1u<<15); R(0xBF80A200) &= ~(1u<<15);
  R(0xBF80A000) &= ~(1u<<15); R(0xBF80A010) &= ~(1u<<15); R(0xBF80A020) &= ~(1u<<15);
  R(0xBF809000) &= ~(1u<<15); R(0xBF802600) &= ~(1u<<15);
  R(0xBF885250) = 0; R(0xBF885080) &= ~1u;
  R(0xBF881060) = 0; R(0xBF881070) = 0;
  ANSELA = 0; ANSELB = 0; ANSELC = 0;
  TRISA |= (1<<0)|(1<<1)|(1<<4)|(1<<7)|(1<<8)|(1<<9)|(1<<10);
  TRISC |= (1<<0)|(1<<3)|(1<<4)|(1<<5)|(1<<6);
  TRISB |= (1<<2)|(1<<9)|(1<<5);
  LATC |= (1<<9)|(1<<7)|(1<<1);
  TRISB &= ~((1<<0)|(1<<1)|(1<<3)|(1<<4)|(1<<7)|(1<<10)|(1<<11)|(1<<13));
  TRISC &= ~((1<<1)|(1<<2)|(1<<7)|(1<<9));
  LATB &= ~(1<<13);
  // SPI2 -> DAC
  RPC8R = 4; SPI2CON = 0; SPI2BRG = 4;
  SPI2CON = (1u<<10) | (1u<<5) | (1u<<4); SPI2CON |= (1u<<15);
  // SPI1 -> ADC (igual que el original)
  SDI1R = 1; RPB8R = 3; SPI1CON = 0; SPI1BRG = 4;
  SPI1CON = (1u<<10) | (1u<<8) | (1u<<6) | (1u<<5); SPI1CON |= (1u<<15);
  bit(&LATC, 7, 0); spi1(0xF000); delay(2000); bit(&LATC, 7, 1);
  adc_read(0);



  // IDENTIFICADOR DE BOTONES: cada botón pequeño enciende el LED de nota de la tecla
  // 1.º botón -> C, 2.º -> C#, ... 12.º -> B.  Teclas de nota -> su propio LED de escala.
  uint8_t cnt[24] = {0};
  for (;;) {
    WDTCONSET = 1;
    keys_read();
    for (int i = 0; i < 40; i++) led[i] = 0;
    for (int i = 0; i < 24; i++) {
      if (raw[i]) { if (cnt[i] < 3) cnt[i]++; } else cnt[i] = 0;
      if (cnt[i] >= 3) {
        if (i < 12) led[LED_GREEN[i]] = 1;
        else led[LED_RED[i - 12]] = 1;
      }
    }
    // entradas Clock (RC0) y Reset (RB9): LEDs de estado 32 y 33 mientras están activas
    led[32] = !(PORTC & 1);
    led[33] = !((PORTB >> 9) & 1);
    leds_show();
    delay(20000);
  }
}

void *memset(void *d, int c, unsigned n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
