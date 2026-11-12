// osc[AV]lab QuantiZer - multimodo v0.2.3 (Cuantizador+ / Turing / Variaciones)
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


  rng = 0x1234567 ^ adc_read(2);
  for (int s = 0; s < 13; s++) for (int k = 0; k < 12; k++) scl[s][k] = 0;
  for (int s = 0; s < 13; s++) { scl[s][0] = 2; scl[s][3] = 1; scl[s][5] = 1; scl[s][7] = 2; scl[s][10] = 1; } // C menor pent.
  int mode = 0;                 // 0 Cuantizador+, 1 Turing, 2 Variaciones
  uint16_t reg = (uint16_t)(rnd() | 1);
  int8_t dev[16] = {0}; int step = 0;
  uint8_t cnt[24] = {0}, held[24] = {0}; uint32_t t_down[12] = {0};
  int clk_prev = 0, out = 0, cur = 0;
  uint32_t last_clk = now() - MS(5000), t = 0;
  int list[80]; uint8_t pref[80]; int n = build_list(list, pref);

  for (;;) {
    WDTCONSET = 1;
    t++;
    uint32_t tn = now();
    // ---------- teclas y botones
    if ((t & 7) == 0) {
      keys_read();
      int s1 = 0;   // v0.2.1: Scale CV desactivado (diagnóstico)
      if (s1 != slot) { slot = s1; n = build_list(list, pref); }
      for (int i = 0; i < 24; i++) {
        int k = raw[i];
        if (k) { if (cnt[i] < 3) cnt[i]++; } else cnt[i] = 0;
        int note = -1;
        if (i < 8) note = i; else if (i < 12) note = i;    // C..G = 0-7, G#..B = 8-11
        if (cnt[i] == 3 && !held[i]) {
          held[i] = 1;
          if (note >= 0) t_down[note] = tn;
          else mode = (mode + 1) % 3;                        // cualquier botón: siguiente modo
        }
        if (!k && held[i]) {
          held[i] = 0;
          if (note >= 0) {
            uint8_t *v = &scl[slot][note];
            if (tn - t_down[note] > MS(600)) *v = (*v == 2) ? 1 : 2;   // pulsación larga: preferida
            else *v = *v ? 0 : 1;                                        // corta: activa/desactiva
            int any = 0; for (int q = 0; q < 12; q++) any |= scl[slot][q];
            if (!any) scl[slot][0] = 1;
            n = build_list(list, pref);
          }
        }
      }
    }
    // ---------- reloj / trigger (RC0, activo en bajo)
    int clk = !(PORTC & 1);
    int edge = clk && !clk_prev;
    clk_prev = clk;
    if (edge) last_clk = tn;
    int trig_mode = (tn - last_clk) < MS(2000);
    uint32_t sl = (~adc_read(2)) & 0x1FFF;   // slider 0..8191

    if (mode == 0) {
      // CUANTIZADOR+: Note CV + slider, cuantizado. Con trigger = sample & hold; sin trigger = continuo
      if (edge || !trig_mode) {
        int x = (adc_read(0) & 0x1FFF) + (int)sl;
        int q = quantize(x, list, pref, n, 0);
        if (q != cur) {
          // histéresis: sólo cambia si la nueva nota gana por un margen
          int dn = x - q * 136, dc = x - cur * 136;
          if (dn < 0) dn = -dn; if (dc < 0) dc = -dc;
          if (edge || dc - dn > 20) cur = q;
        }
        out = cur;
      }
    } else if (mode == 1) {
      // TURING: slider = probabilidad de cambio
      if (edge) {
        uint32_t p = sl * 65535u / 8191u;
        int b = (reg >> 15) & 1;
        if ((rnd() & 0xFFFF) < p) b ^= 1;
        reg = (uint16_t)((reg << 1) | b);
        // 2 octavas; las preferidas cuentan doble
        int w[64], nw = 0;
        for (int i = 0; i < n && list[i] < 24; i++) { w[nw++] = list[i]; if (pref[i] && nw < 64) w[nw++] = list[i]; }
        if (nw == 0) w[nw++] = 0;
        cur = w[((reg & 0xFF) * nw) >> 8];
        out = cur + (adc_read(0) & 0x1FFF) / 136;
      }
    } else {
      // VARIACIONES: tu secuencia por Note CV, cuantizada y deformada por grados de la escala
      if (edge) {
        step = (step + 1) & 15;
        uint32_t p = sl * 65535u / 8191u;
        if (sl < 250) dev[step] = 0;                 // slider abajo del todo: vuelve a tu línea
        else if ((rnd() & 0xFFFF) < p) {
          uint32_t r = rnd() % 100;
          int d = 0;
          if (r < 35) d = 0; else if (r < 55) d = 1; else if (r < 75) d = -1;
          else if (r < 83) d = 2; else if (r < 91) d = -2; else if (r < 96) d = 12; else d = -12;
          dev[step] = (int8_t)d;
        }
        int idx;
        quantize(adc_read(0) & 0x1FFF, list, pref, n, &idx);
        int d = dev[step];
        int o = 0;
        if (d == 12 || d == -12) { o = d; d = 0; }
        idx += d; if (idx < 0) idx = 0; if (idx >= n) idx = n - 1;
        cur = list[idx];
        out = cur + o; if (out < 0) out = cur;
      }
    }
    if (out > 60) out = 60;
    dac((uint32_t)out * 273u);

    // ---------- LEDs: escala fija = permitida, parpadeando = preferida; LED de nota actual = la que suena
    if ((t & 63) == 0) {
      for (int i = 0; i < 40; i++) led[i] = 0;
      for (int k = 0; k < 12; k++) {
        led[LED_GREEN[k]] = scl[slot][k] == 1 || (scl[slot][k] == 2 && ((tn >> 22) & 1));
      }
      int c = cur % 12;
      led[LED_RED[c]] = 1; led[LED_GREEN[c]] = 0;       // la que suena: rojo (LED bicolor de 2 patas: no admite los dos a la vez)
      led[32 + mode] = 1;                               // LED de estado = modo
      leds_show();
    }
  }
}

void *memset(void *d, int c, unsigned n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
