# QuantiZer osc[AV]lab multimodo v0.6.2

Instalar: copia `image.hex` a la raíz del USB (FAT32), enciende con **C** apretada y espera a que deje de parpadear REC.
Desde esta versión los LEDs y las teclas hacen lo que dice el panel.

## KEYBOARD
| LED | Qué hacen las teclas |
|---|---|
| **Keys** | Grabar paso a paso: cada tecla es un paso, **Force 0V = paso ligado**, hasta 32 pasos. Al pasar al siguiente LED la secuencia suena con el reloj. |
| **Scale Edit** (al encender) | Editar escala: corta = nota sí/no · larga = nota preferida (parpadea). |
| **Transpose** | La tecla elige la transposición (C = 0 … B = +11). |
| **Input Range** | Como lo impreso al lado de cada tecla: **C = +10 V · Db = +5 V (1V/oct, por defecto) · D = ±5 V · E DAW / F DIN = reloj 24 ppqn (6 pulsos por paso) · Gb 16th = 1 pulso por paso (por defecto) · A = Trig · Bb = Load · B = Save**. Verde = lo activo. |
| ninguno | Modos: **C = Cuantizador+ · Db = Turing · D = Variaciones · Eb = Arpegiador · E = Armonizador · F = Markov** (la roja marca el modo). |

Trig (A): verde = con reloj hace sample & hold; apagada = sigue la entrada siempre.
Rangos de Note CV:
- **+5 V**: 1V/oct de verdad (0-5 V = 5 octavas). Para secuenciadores y fuentes de pitch: 182, o_C, salidas de pitch del Pam's.
- **+10 V**: 0-10 V repartidos en 5 octavas. Para envolventes/CV unipolares grandes.
- **±5 V**: −5…+5 V repartidos en 5 octavas. Para LFOs bipolares (Pam's, Neutron, Just Friends).
Sync (Eb) y KeyQ (Ab) todavía no hacen nada.

## SLIDER
El valor sólo cambia cuando mueves el slider después de cambiar de modo, así no salta.
| LED | Controla |
|---|---|
| **Notes** (al encender) | Notas (Cuantizador+) / probabilidad (Turing, Variaciones, Markov) / patrón (Arpegiador) / intervalo (Armonizador) |
| **Portamento** | hasta 2 s por octava |
| **Transpose** | −12 … +12 semitonos |
| **Octave** | −2 … +2 |
| **Input Range** | en Cuantizador+: cuántas octavas recorre el slider (1 a 5). En los demás modos: **Longitud** 2 … 32 pasos |
| ninguno | el slider no hace nada |

Al encender, Transpose y Octave arrancan en 0.

## Botones
| Botón | Qué hace |
|---|---|
| **Major / Minor** | Escala mayor o menor; luego aprieta una nota (antes de 4 s) para la tónica. |
| **S1** | Banco de 12 escalas propias; luego una nota elige la ranura. Scale CV mueve la ranura. |
| **S2** y **Record** | Dos bancos de 12 frases (24). **Toque + nota** = carga y toca. **Mantener + nota** = guarda lo último que generó el modo (tantos pasos como Longitud), o la secuencia paso a paso si estás grabando. Otro toque mientras suena = parar. |
| **Reset** | Vuelve al paso 1 (igual que Reset In). **Mantener = Deshacer** (hasta 8). |
| **Clear** | Borra la secuencia en uso y las variaciones. No toca lo guardado. |
| **Force 0V** | Saca 0 V (grabando paso a paso: paso ligado). |

## LEDs
Verde = escala (parpadea = preferida) · Rojo = nota que suena · Octave 1-5 = octava de salida · LEDs de Major/Minor = tipo de escala (parpadea = S1; el de Minor parpadea mientras suena una frase de S2) · LED rojo junto a Clear = Record (fijo grabando, parpadea tocando).

## Modos
- **Cuantizador+**: Note CV + slider, cuantizado. Con reloj hace sample & hold.
- **Turing**: melodías al azar que se repiten; slider en Notes = probabilidad de cambio (abajo = bucle fijo, arriba = azar total); Longitud = largo del bucle.
- **Variaciones**: tu línea de Note CV con desvíos por grados que se quedan pegados a cada paso.
- **Arpegiador**: Note CV = tónica; terceras de tu escala; Notes = patrón; Longitud = notas.
- **Armonizador**: 3ª abajo / 3ª / 4ª / 5ª / 6ª / octava sobre lo que entra.
- **Markov**: aprende tu melodía e inventa otras con el mismo estilo; Notes = cuánto inventa.

## Cómo guardar presets
1. **Frase de Turing (S2 o Record):** cuando suene algo que te gusta → mantén S2 o Record → sin soltar, toca una nota (C…B = ranura 1-12) → guardada al instante (la tecla parpadea en rojo).
2. **Secuencia paso a paso:** KEYBOARD hasta Keys → teclas = pasos, Force 0V = ligado → mantén S2 o Record + nota → guardada.
3. **Escalas de S1 y ajustes:** S1 + nota (ranura) → KEYBOARD a Scale Edit, edita → KEYBOARD a Input Range → B = Save. Bb = Load vuelve a lo guardado.
4. **Volver a una frase:** toca S2 o Record (sin mantener) → toca la nota → suena con el reloj; otro toque = parar.

Si sueltas S2/Record antes de tocar la nota, carga en vez de guardar. Guardar sobre una ranura ocupada la reemplaza. Al encender se carga todo salvo Transpose y Octave (arrancan en 0).
