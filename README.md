# QuantiZer osc[AV]lab — firmware propio (2026-11-12)

**Manual de uso:** https://oscavlab.github.io/quantizer-osc-av-lab/

Firmware propio para el Tiptop QuantiZer (PIC32MX250F128D). Se flashea con un USB FAT32 (MBR) con `image.hex` en la raíz, encendiendo con C apretada.
**Versión actual: v0.6.2** → `versiones/multimodo-v0.6.2/image.hex`. Manual en línea: https://claude.ai/artifact/Qa3vWLaxGNGpSuNUt9dq9P

## Carpetas
- `versiones/` — cada versión entregada: `image.hex` + código (`main.c`, `crt0.S`, `link.ld`, `mkhex.py`) + guía `COMO-USAR.md` cuando existe.

El firmware original de Tiptop y su desensamblado NO están en este repo (son de Tiptop): quedan en el backup privado del proyecto. `mkhex.py` necesita el `image.hex` original de Tiptop para copiar los registros del bootloader.
- `docs/` — `mapa-hardware.md` (pines, ADC, DAC, LEDs, teclas, EEPROM) y `MANUAL-v0.6.2.md`.

## Compilar
```
sudo apt install gcc-mipsel-linux-gnu binutils-mips-linux-gnu
mipsel-linux-gnu-gcc -march=mips32r2 -EL -Os -G0 -mno-abicalls -fno-pic -msoft-float -ffreestanding -nostdlib -nostartfiles -fno-builtin -Wall -T link.ld crt0.S main.c -o fw.elf -Wl,--no-warn-rwx-segments
for s in gen_exc reset text; do mipsel-linux-gnu-objcopy -O binary -j .$s fw.elf $s.bin; done
python3 mkhex.py <ruta al image.hex original de Tiptop>   # copia los registros del bootloader
```

## Historia
| Versión | Qué cambió |
|---|---|
| test1-3 | Pruebas de hardware: LEDs, teclas (apagar USB del bootloader), DAC 14 bits |
| turing-v0.1 | Primer Turing |
| multimodo v0.2 | Cuantizador+ / Turing / Variaciones |
| v0.2.1–v0.2.3 | Scale CV off, LEDs en grupos de 8 bits, nota actual en rojo |
| identificar-botones | Diagnóstico de botones |
| v0.3 | Interfaz original: KEYBOARD, SLIDER, Major/Minor, S1/S2, Record/Reset/Clear/Force 0V, guardado en EEPROM |
| v0.4 | S2 y Record = 24 frases guardadas, grabación paso a paso, deshacer (mantener Reset) |
| v0.5 | Arpegiador, Armonizador, Markov |
| v0.5.1 | Arreglo cuelgue al cambiar escala (reinicio por watchdog); Rango = octavas del slider |
| v0.5.2 | Note CV 1V/oct real (0-5 V) |
| v0.5.3 | Transpose y Octave en 0 al encender |
| v0.6 | LEDs y teclas como el panel; Input Range con C/Db/A/Bb/B |
| v0.6.1 | Rangos del ADC programados (antes leía la mitad), ±5 V, DIN/DAW ÷6, Longitud hasta 32 |
| v0.6.2 | Turing: probabilidad hasta 50% (como la Turing Machine); ±5 V no transpone Turing |
