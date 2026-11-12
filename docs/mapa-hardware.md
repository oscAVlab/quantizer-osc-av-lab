# Tiptop QuantiZer: mapa del hardware (sacado del firmware oficial v1R3D)

Fuente: image.hex de QuantiZer_1r3d.zip, desensamblado (MIPS32r2 little-endian). Nada probado en el módulo todavía.

## Chip y memoria
- PIC32MX250F128D (44 pines). Sin ADC interno (ANSELA/B/C = 0).
- App en 0x1D00A180 - 0x1D01232C (~33 KB). Por debajo, el cargador USB (no viene en el hex, no se toca).
- El hex también trae registros en boot flash 0x1FC00480 - 0x1FC00BFF (incluye config words). Copiarlos tal cual en nuestro firmware.
- Actualización: pendrive FAT32 (MBR) con image.hex, mantener C al encender (o Reset largo con el pendrive puesto).

## Salida de CV (DAC)
- SPI2: SDO2 = RC8, SCK2 = RB15, CS = RC9 (activo bajo). Modo 16 bits, maestro.
- DAC de 14 bits, palabra cruda 0-16383 = 0-5 V. **273 pasos = 1 semitono** (3276 = 1 octava). El original usa una tabla de calibración en RAM (0xA00037E4).

## Entradas analógicas (ADC externo)
- SPI1: SDO1 = RB8, SDI1 = RB5, SCK1 = RB14, CS = RC7 (activo bajo). 16 bits, SPI1BRG = 4.
- Comandos de canal 0x8030 / 0x8430 / 0x8830 / 0x8C30 (canales 0-3); 0xF000 al iniciar. ADC de 4 canales y 12 bits (tipo AD7924).
- ch0 = Note CV (136 pasos = 1 semitono), ch1 = Scale CV (/630), ch2 = slider (invertido: ~valor & 0x1FFF). Resultado de 13 bits.

## LEDs
- Registro de desplazamiento por software: dato = RB3, reloj = RB4 (flanco de subida).
- **5 grupos de 8 bits** (40 LEDs), primero el bit 8g+7; dirección de grupo en RB0, RB1, RB7 (7 = reposo, luego 0-4 para cargar). Verificado en 0x9D00D228.
- Marco principal en RAM 0xA00034EC.

## Tabla de LEDs (posición en la cadena, notas C..B)
- Escala (tabla 0xA0000104): 27 26 25 24 15 14 13 12 11 10 9 8
- Nota actual (tabla 0xA00001A0): 19 18 17 16 7 6 5 4 3 2 1 0
- 32-36: octava de la nota actual (uno encendido). 20-23, 28-31, 37-38: otros.

## Teclas (activo en bajo)
- Fila 0-7 = dirección RB11 (bit0), RB10 (bit1), RC2 (bit2).
- Notas C..G = línea RB2, filas 0-7. Notas G#..B = línea RC6, filas 0-3.
- Botones: línea RC6 filas 4-7 y línea RC5 filas 0-7 (función de cada uno por confirmar).
- Entrada de trigger: RC0 (activo en bajo). RB9: segunda entrada (¿reset?).

## Pines
- Entradas digitales: RA0, RA1, RA4, RA7, RA8, RA9, RA10, RB2, RB9, RC0, RC3, RC4, RC5, RC6 (teclas, botones, Clock y Reset; falta asignar cada una).
- Salidas: RB0, RB1, RB3, RB4, RB7, RB10, RB11, RB13, RC1, RC2, RC7, RC9.

## Pendiente
- Qué pin o bit es cada tecla, botón y LED. Las funciones de lectura están en 0x9D00F6A0 y 0x9D010124-0x9D010ECC.
- Clock y Reset.
- Dirección de arranque que usa el cargador.
