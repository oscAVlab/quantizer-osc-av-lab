// osc[AV]lab QuantiZer - multimodo v0.6.2 (LEDs y teclas como en el panel)
// Interfaz original (KEYBOARD / SLIDER / Major / Minor / S1 / S2 / Record / Reset / Clear / Force 0V)
// + modos propios (Cuantizador+ / Turing / Variaciones) + guardado en la EEPROM.
// Mapa de hardware sacado del firmware oficial v1R3D (ver mapa-hardware.md).
#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(a))
#define TRISA  R(0xBF886010)
#define ANSELA R(0xBF886000)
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
static inline uint32_t now(void) { uint32_t c; __asm__ volatile("mfc0 %0, $9" : "=r"(c)); return c; }
#define MS(x) ((uint32_t)(x) * 20000u)   // contador del núcleo ~20 MHz (estimado)

// ---------------- LEDs: 5 grupos x 8 bits (verificado con el original, 0x9D00D228)
// 0-7,16-19 nota actual (rojo) · 8-15,24-27 escala (verde) · 20-23 modo KEYBOARD
// 28-31,39 modo SLIDER · 32-36 octava · 37/38 tipo de escala
static uint8_t led[40];
static const uint8_t LED_GREEN[12] = {27, 26, 25, 24, 15, 14, 13, 12, 11, 10, 9, 8};   // C..B
static const uint8_t LED_RED[12]   = {19, 18, 17, 16, 7, 6, 5, 4, 3, 2, 1, 0};          // C..B
static const uint8_t LED_SLIDER[6] = {0, 28, 29, 30, 31, 39};   // 0 = sin LED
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

// ---------------- SPI1: ADC (16 bits, CS RC7) y EEPROM (8 bits, CS RC1), igual que el original
static uint16_t spi1(uint16_t w) {
  SPI1BUF = w;
  while (!(SPI1STAT & 1)) {}
  return (uint16_t)SPI1BUF;
}
static void spi1_adc(void) {      // 0x9D00E2C0
  SPI1CON = 0; SPI1BRG = 4;
  SPI1CON = (1u<<10) | (1u<<8) | (1u<<6) | (1u<<5); SPI1CON |= (1u<<15);
}
static void spi1_eep(void) {      // 0x9D00BF28
  SPI1CON = 0; SPI1BRG = 64;
  SPI1CON = (1u<<9) | (1u<<6) | (1u<<5); SPI1CON |= (1u<<15);
}
// el ADC (AD7327-like) tiene rangos programables por canal: lo mismo que hace el original en 0x9D00BE8C
// 0xBFE0 = todos 0-10 V · 0xAFE0 = Note CV +/-5 V y el resto 0-10 V
static void adc_word(uint16_t w) { delay(20); bit(&LATC, 7, 0); delay(20); spi1(w); delay(200); bit(&LATC, 7, 1); }
static uint16_t adc_read(int ch) {
  bit(&LATC, 7, 0); spi1(0x8030 | (ch << 10)); bit(&LATC, 7, 1);
  delay(50);
  bit(&LATC, 7, 0); uint16_t v = spi1(0); bit(&LATC, 7, 1);
  return v;
}

// EEPROM SPI tipo 25xx (direcciones de 24 bits; el original usa 0x0000-0x34FF, nosotros 0x8000)
#define EEP_BASE 0x8000u
static void eep_cmd(uint8_t c) { bit(&LATC, 1, 0); delay(50); spi1(c); delay(50); bit(&LATC, 1, 1); delay(50); }
static void eep_wait(void) {
  uint32_t t0 = now();
  for (;;) {
    bit(&LATC, 1, 0); delay(50); spi1(5); uint8_t s = (uint8_t)spi1(0); bit(&LATC, 1, 1);
    if (!(s & 1) || now() - t0 > MS(30)) break;
    delay(500);
  }
}
static void eep_write(uint32_t a, const uint8_t *d, int n) {   // en bloques de 64 alineados
  spi1_eep();
  while (n > 0) {
    int k = 64 - (a & 63); if (k > n) k = n;
    eep_cmd(6);
    bit(&LATC, 1, 0); delay(50);
    spi1(2); spi1((a >> 16) & 255); spi1((a >> 8) & 255); spi1(a & 255);
    for (int i = 0; i < k; i++) spi1(d[i]);
    delay(50); bit(&LATC, 1, 1);
    eep_wait();
    a += k; d += k; n -= k;
    WDTCONSET = 1;
  }
  spi1_adc();
}
static void eep_read(uint32_t a, uint8_t *d, int n) {
  spi1_eep();
  bit(&LATC, 1, 0); delay(50);
  spi1(3); spi1((a >> 16) & 255); spi1((a >> 8) & 255); spi1(a & 255);
  for (int i = 0; i < n; i++) d[i] = (uint8_t)spi1(0);
  delay(50); bit(&LATC, 1, 1);
  spi1_adc();
}

// ---------------- teclas: fila (RB11,RB10,RC2) x linea (RB2 / RC6 / RC5), activo en bajo
// raw 0-11 = notas C..B · 12 S1 · 13 S2 · 14 Major · 15 Minor · 16 Record · 17 Reset
// 18 Force 0V · 19 Clear · 20 KEYBOARD · 21 SLIDER  (sacado de los manejadores del original)
enum { B_S1 = 12, B_S2, B_MAJ, B_MIN, B_REC, B_RST, B_F0V, B_CLR, B_KBD, B_SLD };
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

// ---------------- estado (todo lo que se guarda va en st[])
// escalas: 1 = permitida, 2 = preferida
#define ST_SIZE 1152
static uint8_t st[ST_SIZE] __attribute__((aligned(4)));
#define S_MAGIC   0     // 'Q','Z','0','4'
#define S_MODE    4     // 0 Cuantizador+, 1 Turing, 2 Variaciones, 3 Arpegiador, 4 Armonizador, 5 Markov
#define S_TYPE    5     // 0 Major, 1 Minor, 2 S1
#define S_ROOT    6
#define S_SLOT    7     // ranura 0-11 dentro de S1/S2
#define S_KTRANS  8     // transposición por teclado 0-11
#define S_TRIG    10    // 0 = sample & hold con reloj (por defecto), 1 = siempre continuo
#define S_INRANGE 9     // rango de Note CV: 0 = +5 V (1V/oct, por defecto), 1 = +10 V, 2 = +/-5 V
#define S_CLKDIV  11    // reloj: 0 = 16th (1 pulso por paso), 1 = DIN / DAW (24 ppqn: 6 pulsos por paso)
#define S_PARAM   16    // 6 x uint16: notas/prob, portamento, transp., octava, rango, longitud
#define S_USER    32    // escala de trabajo Major/Minor (12)
#define S_BANK    48    // S1: [12][12]
#define S_SEQ     336   // S2: 12 frases x 34 bytes (largo, 32 notas, -1 = ligado)
#define S_RSEQ    744   // Record: 12 secuencias grabadas x 34 bytes
#define param ((uint16_t *)(st + S_PARAM))
static const uint8_t MAJ[12] = {1,0,1,0,1,1,0,1,0,1,0,1};
static const uint8_t MIN[12] = {1,0,1,1,0,1,0,1,1,0,1,0};

static void defaults(void) {
  for (int i = 0; i < ST_SIZE; i++) st[i] = 0;
  st[0] = 'Q'; st[1] = 'Z'; st[2] = '0'; st[3] = '5';
  st[S_TYPE] = 1; st[S_ROOT] = 0;
  for (int k = 0; k < 12; k++) st[S_USER + k] = MIN[k];
  for (int b = 0; b < 12; b++) for (int k = 0; k < 12; k++) st[S_BANK + b * 12 + k] = MIN[(k + 12 - b) % 12];
  param[0] = 0; param[1] = 0; param[2] = 4096; param[3] = 4096; param[4] = 8191; param[5] = 3700;
}
static void set_type_scale(int type, int root) {      // Major / Minor con tónica
  const uint8_t *p = type ? MIN : MAJ;
  for (int k = 0; k < 12; k++) st[S_USER + k] = p[(k + 12 - root) % 12];
  st[S_USER + root] = 2;                                  // tónica preferida
}

static int list[80]; static uint8_t pref[80]; static int nlist;
static uint8_t *W;   // escala activa
static void build_list(void) {
  int any = 0; for (int k = 0; k < 12; k++) any |= W[k];
  if (!any) W[st[S_ROOT]] = 1;
  nlist = 0;
  for (int o = 0; o < 6; o++)
    for (int k = 0; k < 12; k++)
      if (W[k]) { list[nlist] = o * 12 + k; pref[nlist] = (W[k] == 2); nlist++; }
}
static int quantize(int x, int *idx) {   // x en pasos de ADC (136 = 1 semitono)
  int best = 0, bs = 1 << 30;
  for (int i = 0; i < nlist; i++) {
    int d = x - list[i] * 136; if (d < 0) d = -d;
    if (pref[i]) d -= 82;
    if (d < bs) { bs = d; best = i; }
  }
  if (idx) *idx = best;
  return list[best];
}

// ---------------- deshacer: 8 fotos de Turing / Variaciones / escala
static uint32_t reg; static int8_t dev[32];
static uint8_t mk[12][12]; static int mk_prev, astep, hidx, clkcnt;
static struct { uint32_t reg; int8_t dev[32]; uint8_t w[12]; uint8_t *wp; } und[8];
static int und_top, und_n;
static void undo_push(void) {
  und_top = (und_top + 1) & 7; if (und_n < 8) und_n++;
  und[und_top].reg = reg; und[und_top].wp = W;
  for (int i = 0; i < 32; i++) und[und_top].dev[i] = dev[i];
  for (int i = 0; i < 12; i++) und[und_top].w[i] = W[i];
}
static int undo_pop(void) {
  if (!und_n) return 0;
  reg = und[und_top].reg;
  for (int i = 0; i < 32; i++) dev[i] = und[und_top].dev[i];
  for (int i = 0; i < 12; i++) und[und_top].wp[i] = und[und_top].w[i];
  und_top = (und_top + 7) & 7; und_n--;
  build_list();
  return 1;
}

static void pick_W(int scv) {      // escala activa según tipo / ranura (nunca deja W vacío)
  W = st[S_TYPE] == 2 ? st + S_BANK + ((st[S_SLOT] + scv) % 12) * 12 : st + S_USER;
  build_list();
}

static void adc_range(void) { adc_word(st[S_INRANGE] == 2 ? 0xAFE0 : 0xBFE0); }

static void load_state(void) {
  eep_read(EEP_BASE, st, ST_SIZE);
  if (!(st[0] == 'Q' && st[1] == 'Z' && st[2] == '0' && st[3] == '5') ||
      st[S_MODE] > 5 || st[S_TYPE] > 2 || st[S_ROOT] > 11 || st[S_SLOT] > 11 || st[S_KTRANS] > 11)
    defaults();
  for (int i = 0; i < 6; i++) if (param[i] > 8191) param[i] = 4096;
  if (st[S_INRANGE] > 2) st[S_INRANGE] = 0;
  if (st[S_CLKDIV] > 1) st[S_CLKDIV] = 0;
  adc_range();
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
  RPC8R = 4; SPI2CON = 0; SPI2BRG = 4;
  SPI2CON = (1u<<10) | (1u<<5) | (1u<<4); SPI2CON |= (1u<<15);
  SDI1R = 1; RPB8R = 3; spi1_adc();
  bit(&LATC, 7, 0); spi1(0xF000); delay(2000); bit(&LATC, 7, 1);
  adc_read(0);
  adc_range();

  rng = 0x1234567 ^ adc_read(2);
  mk_prev = -1; hidx = -1;

  // cargar lo guardado
  load_state();
  param[2] = 4096; param[3] = 4096; st[S_KTRANS] = 0;     // al encender: transponer 0 y octava 0

  int kbd = 2;                 // como el panel: 0 (sin LED) Modos, 1 Keys (paso a paso), 2 Scale Edit, 3 Transpose, 4 Input Range
  int sld = 1;                 // como el panel: 0 (sin LED) quieto, 1 Notes, 2 Portamento, 3 Transpose, 4 Octave, 5 Input Range (rango / longitud)
  int rec = 0, pos = 0;        // Record 0 off / 1 graba paso a paso / 2 reproduce
  int seqlen = 0, playslot = -1, lastrec = -1, savedkey = -1;
  int8_t hist[32]; int hpos = 0, hcount = 0;   // últimas notas generadas (para guardar frases)
  int force0 = 0;
  int pending = 0;             // 1 = esperando tónica (Major/Minor), 2 = esperando ranura (S1/S2)
  uint32_t t_pending = 0, t_saved = 0;
  int8_t seq[32]; for (int i = 0; i < 32; i++) seq[i] = -1;
  reg = rnd() | 1;
  int step = 0, lstep = 0, pushed = 0; uint32_t t_rst = 0, t_undo = 0;
  uint8_t cnt[24] = {0}, held[24] = {0}; uint32_t t_down[12] = {0};
  int clk_prev = 0, rst_prev = 0, out = 0, cur = 0;
  uint32_t last_clk = now() - MS(5000), t = 0, t_last = now();
  uint32_t sl_ref = 0; int picked = 1;
  int scv = 0;                 // desplazamiento de ranura por Scale CV
  uint32_t dac_pos = 0, acc = 0;

  for (;;) {
    WDTCONSET = 1;
    t++;
    uint32_t tn = now();
    int len = 2 + (int)(param[5] * 31u / 8192u);          // 2..32

    // escala activa
    int sl_now = st[S_SLOT];
    if (st[S_TYPE] == 2) sl_now = (st[S_SLOT] + scv) % 12;
    uint8_t *Wn = st[S_TYPE] == 2 ? st + S_BANK + sl_now * 12 : st + S_USER;
    if (Wn != W) { W = Wn; build_list(); }
    if (pending && tn - t_pending > MS(4000)) pending = 0;

    // ---------- teclas y botones
    if ((t & 7) == 0) {
      keys_read();
      // Scale CV: elige ranura dentro de S1/S2 (con histéresis)
      int v = adc_read(1) & 0x1FFF;
      int c = (v + 315) / 630; if (c > 11) c = 11;
      if (c != scv) { int d = v - scv * 630; if (d < 0) d = -d; if (d > 420) scv = c; }

      for (int i = 0; i < 22; i++) {
        int k = raw[i];
        if (k) { if (cnt[i] < 3) cnt[i]++; } else cnt[i] = 0;
        if (cnt[i] == 3 && !held[i]) {
          held[i] = 1;
          if (i < 12) {
            t_down[i] = tn;
            if (held[B_S2] || held[B_REC]) {                        // S2/Record apretado + nota = guardar
              int bank = held[B_REC] ? 1 : 0;
              uint8_t *f = st + (bank ? S_RSEQ : S_SEQ) + i * 34;
              if (rec == 1 && seqlen > 0) { f[0] = seqlen; for (int q = 0; q < seqlen; q++) f[1 + q] = (uint8_t)seq[q]; }
              else { int L = len < hcount ? len : hcount; if (L < 1) L = 1;
                     f[0] = L; for (int q = 0; q < L; q++) f[1 + q] = (uint8_t)hist[(hpos - L + q) & 31]; }
              eep_write(EEP_BASE + (f - st), f, 34);
              savedkey = i; t_saved = tn; pending = 0; held[i] = 2; held[bank ? B_REC : B_S2] = 2;
            }
            else if (pending == 3 || pending == 4) {                // S2/Record y luego nota = cargar y tocar
              uint8_t *f = st + (pending == 4 ? S_RSEQ : S_SEQ) + i * 34;
              if (f[0] >= 1 && f[0] <= 32) { seqlen = f[0]; for (int q = 0; q < seqlen; q++) seq[q] = (int8_t)f[1 + q];
                rec = 2; pos = 0; playslot = i + (pending == 4 ? 12 : 0); if (kbd == 1) kbd = 2; }
              pending = 0; held[i] = 2;
            }
            else if (rec == 1) {                                    // grabación paso a paso
              if (seqlen < 32) { seq[seqlen++] = (int8_t)(24 + i); lastrec = i; cur = 24 + i; }
              held[i] = 2;
            }
            else if (pending == 1) { st[S_ROOT] = i; set_type_scale(st[S_TYPE], i); build_list(); pending = 0; held[i] = 2; }
            else if (pending == 2) { st[S_SLOT] = i; pick_W(scv); pending = 0; held[i] = 2; }
            else if (kbd == 3) { st[S_KTRANS] = i; }
            else if (kbd == 4) {                                    // Input Range: teclas como en el panel
              if (i == 11) { eep_write(EEP_BASE, st, ST_SIZE); t_saved = tn; savedkey = -1; }   // B  Save
              else if (i == 10) { load_state(); pick_W(scv); t_saved = tn; savedkey = -1; }   // Bb Load
              else if (i == 9) st[S_TRIG] = !st[S_TRIG];                                // A  Trig
              else if (i == 0) { st[S_INRANGE] = 1; adc_range(); }                      // C  +10 V
              else if (i == 1) { st[S_INRANGE] = 0; adc_range(); }                      // Db +5 V
              else if (i == 2) { st[S_INRANGE] = 2; adc_range(); }                      // D  +/-5 V
              else if (i == 6) st[S_CLKDIV] = 0;                                        // Gb 16th
              else if (i == 4 || i == 5) st[S_CLKDIV] = 1;                              // E DAW / F DIN
            }
            else if (kbd == 0) { if (i < 6) st[S_MODE] = i; }
          } else switch (i) {
            case B_MAJ: case B_MIN:
              st[S_TYPE] = (i == B_MIN); set_type_scale(st[S_TYPE], st[S_ROOT]);
              pick_W(scv); pending = 1; t_pending = tn; break;
            case B_S1: st[S_TYPE] = 2; pick_W(scv); pending = 2; t_pending = tn; break;
            case B_S2: case B_REC:
              if (rec == 2 && playslot >= 0) { rec = 0; playslot = -1; pending = 0; }   // tocando: parar
              else { pending = i == B_S2 ? 3 : 4; t_pending = tn; }
              break;
            case B_RST: pos = 0; step = 0; clkcnt = 0; t_rst = tn; break;
            case B_CLR: seqlen = 0; lastrec = -1; for (int q = 0; q < 32; q++) dev[q] = 0; pos = 0; if (rec == 2) { rec = 0; playslot = -1; } break;
            case B_F0V: if (rec == 1) { if (seqlen < 32) seq[seqlen++] = -1; } else force0 = !force0; break;   // grabando: paso ligado
            case B_KBD:
              kbd = (kbd + 1) % 5; pending = 0;
              if (kbd == 1) { rec = 1; seqlen = 0; playslot = -1; lastrec = -1; }          // LED 1: grabar paso a paso
              else if (kbd == 2 && rec == 1) { rec = seqlen ? 2 : 0; pos = 0; }        // al salir: la toca
              break;
            case B_SLD: sld = (sld + 1) % 6; sl_ref = (~adc_read(2)) & 0x1FFF; picked = 0; break;
          }
        }
        if (i == B_RST && held[i] == 1 && tn - t_rst > MS(600)) { if (undo_pop()) t_undo = tn; held[i] = 2; }   // mantener Reset = deshacer
        if (!k && held[i]) {
          if (i < 12 && held[i] == 1 && kbd == 2) {           // editar escala al soltar
            undo_push();
            uint8_t *p = &W[i];
            if (tn - t_down[i] > MS(600)) *p = (*p == 2) ? 1 : 2;   // larga: preferida
            else *p = *p ? 0 : 1;                                   // corta: activa/desactiva
            build_list();
          }
          held[i] = 0;
        }
      }
    }

    // ---------- slider: mueve el parámetro de su modo (sólo después de moverlo un poco)
    uint32_t sl = (~adc_read(2)) & 0x1FFF;
    if (!picked) { int d = (int)sl - (int)sl_ref; if (d < 0) d = -d; if (d > 150) picked = 1; }
    static const int8_t SP[6] = {-1, 0, 1, 2, 3, 4};
    int pi = SP[sld]; if (pi == 4 && st[S_MODE] != 0) pi = 5;    // Input Range: rango en Cuantizador+, longitud en los demás
    if (picked && pi >= 0) param[pi] = (uint16_t)sl;
    int oct   = (int)(param[3] * 5u / 8192u) - 2;
    int trans = (int)(param[2] * 25u / 8192u) - 12 + st[S_KTRANS];
    uint32_t porta = param[1] * 2000u / 8191u;               // ms por octava

    // ---------- reloj (RC0) y reset (RB9), activos en bajo
    int clk = !(PORTC & 1);
    int edge = clk && !clk_prev; clk_prev = clk;
    if (edge && st[S_CLKDIV]) { edge = (clkcnt == 0); clkcnt = (clkcnt + 1) % 6; }
    int rs = !((PORTB >> 9) & 1);
    if (rs && !rst_prev) { pos = 0; step = 0; clkcnt = 0; }
    rst_prev = rs;
    if (edge) last_clk = tn;
    int trig_mode = !st[S_TRIG] && (tn - last_clk) < MS(2000);

    // ---------- nota
    int x = adc_read(0) & 0x1FFF;
    if (st[S_INRANGE] == 0) x <<= 1;                         // 0-5 V: igual que el original (0x9D00E3F8)
    int mode = st[S_MODE];
    if (rec == 1) {
      // grabando paso a paso: suena la última tecla
    } else if (rec == 2 && seqlen > 0) {
      if (edge) { int8_t s = seq[pos % seqlen]; if (s >= 0) cur = s; pos = (pos + 1) % seqlen; }
    } else if (mode == 0) {
      // CUANTIZADOR+: Note CV + slider (modo Notas). Con reloj = sample & hold
      if (edge || !trig_mode) {
        int y = x + (int)(param[0] * ((1 + param[4] * 4u / 8192u) * 1632u) / 8191u);   // Rango = 1..5 octavas de slider
        int q = quantize(y, 0);
        if (q != cur) {
          int dn = y - q * 136, dc = y - cur * 136;
          if (dn < 0) dn = -dn; if (dc < 0) dc = -dc;
          if (edge || dc - dn > 20) cur = q;
        }
      }
    } else if (mode == 1) {
      // TURING: slider (modo Notas) = probabilidad de cambio, Longitud = largo del registro
      if (edge) {
        uint32_t p = param[0] * 32768u / 8191u;        // como la Turing Machine: abajo = bucle fijo, arriba = 50% = azar total
        int L = len;                                   // 2..32 pasos
        int b = (reg >> (L - 1)) & 1;
        if ((rnd() & 0xFFFF) < p) { if (!pushed) { undo_push(); pushed = 1; } b ^= 1; }
        if (++lstep >= L) { lstep = 0; pushed = 0; }
        reg = (reg << 1) | b;
        int w[64], nw = 0;
        for (int i = 0; i < nlist && list[i] < 24; i++) { w[nw++] = list[i]; if (pref[i] && nw < 64) w[nw++] = list[i]; }
        if (nw == 0) w[nw++] = 0;
        int xt = st[S_INRANGE] == 2 ? x - 4096 : x; if (xt < 0) xt = 0;   // en ±5 V, 0 V no transpone
        cur = w[((reg & 0xFF) * nw) >> 8] + xt / 136;
      }
    } else if (mode == 2) {
      // VARIACIONES: deforma tu línea de Note CV por grados de la escala
      if (edge) {
        step = (step + 1) % len;
        if (step == 0) pushed = 0;
        uint32_t p = param[0] * 65535u / 8191u;
        if (param[0] < 250) dev[step] = 0;
        else if ((rnd() & 0xFFFF) < p) {
          uint32_t r = rnd() % 100;
          int d = 0;
          if (r < 35) d = 0; else if (r < 55) d = 1; else if (r < 75) d = -1;
          else if (r < 83) d = 2; else if (r < 91) d = -2; else if (r < 96) d = 12; else d = -12;
          if (dev[step] != d && !pushed) { undo_push(); pushed = 1; }
          dev[step] = (int8_t)d;
        }
        int idx; quantize(x, &idx);
        int d = dev[step], o = 0;
        if (d == 12 || d == -12) { o = d; d = 0; }
        idx += d; if (idx < 0) idx = 0; if (idx >= nlist) idx = nlist - 1;
        cur = list[idx] + o; if (cur < 0) cur = list[idx];
      }
    } else if (mode == 3) {
      // ARPEGIADOR: Note CV = tónica; apila terceras de la escala (grado 0, 2, 4, 6...)
      // slider (Notas) = patrón: arriba / abajo / ida y vuelta / azar · Longitud = notas del arpegio
      if (edge) {
        int idx; quantize(x, &idx);
        int pat = param[0] * 4u / 8192u, n = len, k;
        if (pat == 0) k = astep % n;
        else if (pat == 1) k = n - 1 - (astep % n);
        else if (pat == 2) { int per = 2 * (n - 1); int a = astep % per; k = a < n ? a : per - a; }
        else k = rnd() % n;
        astep++;
        int j = idx + 2 * k; while (j >= nlist) j -= 7; if (j < 0) j = idx;
        cur = list[j];
      }
    } else if (mode == 4) {
      // ARMONIZADOR: intervalo diatónico sobre lo que entra (slider en Notas elige el intervalo)
      if (edge || !trig_mode) {
        static const int8_t IV[6] = {-2, 2, 3, 4, 5, 99};   // 3ª abajo, 3ª, 4ª, 5ª, 6ª, octava
        int iv = IV[param[0] * 6u / 8192u];
        int idx; quantize(x, &idx);
        int dn = x - list[idx] * 136; if (dn < 0) dn = -dn;
        if (edge || dn < 50 || hidx < 0) hidx = idx;               // histéresis en la entrada
        int q;
        if (iv == 99) q = list[hidx] + 12;
        else { int j = hidx + iv; if (j < 0) j = 0; if (j >= nlist) j = nlist - 1; q = list[j]; }
        cur = q;
      }
    } else {
      // MARKOV: aprende qué nota sigue a cuál en tu melodía e inventa otras con el mismo estilo
      // slider (Notas) abajo = sólo escucha y repite; arriba = inventa
      if (edge) {
        int in = quantize(x, 0), pc = in % 12;
        if (mk_prev >= 0) {
          if (mk[mk_prev][pc] == 255) for (int a = 0; a < 12; a++) mk[mk_prev][a] >>= 1;
          mk[mk_prev][pc]++;
        }
        mk_prev = pc;
        uint32_t p = param[0] * 65535u / 8191u;
        if (param[0] < 250 || (rnd() & 0xFFFF) >= p) cur = in;
        else {
          int from = ((cur % 12) + 12) % 12, tot = 0;
          for (int a = 0; a < 12; a++) tot += mk[from][a];
          if (!tot) cur = in;
          else {
            int r = rnd() % tot, c = 0;
            while (r >= mk[from][c]) { r -= mk[from][c]; c++; }
            int nn = (cur / 12) * 12 + c;
            if (nn - cur > 6) nn -= 12; if (cur - nn > 6) nn += 12;
            if (nn < 0) nn += 12; if (nn > 60) nn -= 12;
            cur = nn;
          }
        }
      }
    }
    if (rec == 0 && edge) { hist[hpos] = (int8_t)cur; hpos = (hpos + 1) & 31; if (hcount < 32) hcount++; }

    out = cur + oct * 12 + trans;
    if (out < 0) out = 0; if (out > 60) out = 60;
    uint32_t target = force0 ? 0 : (uint32_t)out * 273u;

    // ---------- portamento (lineal, ms por octava)
    uint32_t el = tn - t_last; t_last = tn; if (el > 200000u) el = 200000u;
    if (porta < 3) { dac_pos = target; acc = 0; }
    else {
      acc += 3276u * el;
      uint32_t den = porta * 20000u, d = acc / den; acc -= d * den;
      if (dac_pos < target) { dac_pos += d; if (dac_pos > target) dac_pos = target; }
      else if (dac_pos > target) { dac_pos = (dac_pos - target > d) ? dac_pos - d : target; }
    }
    dac(dac_pos);

    // ---------- LEDs
    if ((t & 63) == 0) {
      int blink = (tn >> 22) & 1, fast = (tn >> 20) & 1;
      for (int i = 0; i < 40; i++) led[i] = 0;
      for (int k = 0; k < 12; k++) led[LED_GREEN[k]] = W[k] == 1 || (W[k] == 2 && blink);
      int red = -1, redblink = 0;
      if (tn - t_undo < MS(400)) { for (int k = 0; k < 12; k++) led[LED_GREEN[k]] = 0; }   // destello al deshacer
      if (savedkey >= 0 && tn - t_saved < MS(1500)) { red = savedkey; redblink = 1; }
      else if (pending >= 3) { red = playslot >= 0 ? playslot % 12 : 0; redblink = 1; }
      else if (rec == 1) { red = lastrec; }
      else if (pending == 1) { red = st[S_ROOT]; redblink = 1; }
      else if (pending == 2) { red = st[S_SLOT]; redblink = 1; }
      else if (kbd == 3) red = st[S_KTRANS];
      else if (kbd == 4) { red = 11; redblink = tn - t_saved > MS(1500);
        for (int k = 0; k < 12; k++) led[LED_GREEN[k]] = 0; led[LED_GREEN[st[S_INRANGE] == 1 ? 0 : st[S_INRANGE] == 2 ? 2 : 1]] = 1; led[LED_GREEN[st[S_CLKDIV] ? 5 : 6]] = 1; led[LED_GREEN[9]] = !st[S_TRIG]; }
      else if (kbd == 0) { for (int k = 0; k < 12; k++) led[LED_GREEN[k]] = 0; red = mode; }
      else red = ((cur % 12) + 12) % 12;
      if (red >= 0 && (!redblink || fast)) { led[LED_RED[red]] = 1; led[LED_GREEN[red]] = 0; }
      if (kbd) led[19 + kbd] = 1;                       // 20-23
      if (sld) led[LED_SLIDER[sld]] = 1;                // 28-31, 39
      if (!force0) { int o = out / 12; if (o > 4) o = 4; led[32 + o] = 1; }
      int ty = st[S_TYPE];
      if (ty == 0) led[38] = 1; else if (ty == 1) led[37] = 1;
      else led[38] = blink;
      if (playslot >= 0 && playslot < 12) led[37] = blink;   // tocando una frase de S2
      leds_show();
      bit(&LATB, 13, rec == 1 || (rec == 2 && blink));  // LED de Record
    }
  }
}

void *memset(void *d, int c, unsigned n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
