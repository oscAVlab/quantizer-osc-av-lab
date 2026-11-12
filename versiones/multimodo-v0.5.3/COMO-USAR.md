# QuantiZer osc[AV]lab multimodo v0.5.3

Instalar: copia `image.hex` a la raíz del USB (FAT32), enciende con **C** apretada y espera a que deje de parpadear REC.

## Botones
| Botón | Qué hace |
|---|---|
| **Major / Minor** | Pone escala mayor o menor. Luego aprieta una nota (antes de 4 s) para elegir la tónica; la tónica parpadea en rojo mientras espera. |
| **S1** | Banco de 12 escalas propias. Luego aprieta una nota para elegir la ranura (C = 1 … B = 12). Scale CV mueve la ranura. |
| **S2** y **Record** | Dos bancos de 12 frases cada uno (24 en total). **Toque + nota** = carga y toca esa frase con el reloj. **Mantener + nota** = guarda ahí lo último que generó Turing/Variaciones/Cuantizador (tantos pasos como Longitud), o la secuencia paso a paso si estás grabando. Se guarda al tiro en la memoria. Otro toque mientras suena = parar. |
| **KEYBOARD** | Cambia qué hacen las teclas de nota (ver abajo). |
| **SLIDER** | Cambia qué controla el slider (ver abajo). |
| **Reset** | Vuelve al paso 1 (igual que el jack Reset In). **Mantenlo apretado = Deshacer**: vuelve atrás el último cambio de Turing, de Variaciones o de la escala (hasta 8 veces, una por cada vez que lo mantienes). |
| **Clear** | Borra la secuencia grabada y las variaciones. |
| **Force 0V** | Saca 0 V hasta que lo vuelvas a apretar. |

## KEYBOARD (LEDs 1-4 de modo teclado)
| LED | Modo | Teclas |
|---|---|---|
| ninguno | Editar escala | corta = nota sí/no · larga = nota preferida (parpadea) |
| 1 | Grabar paso a paso | cada tecla es un paso, **Force 0V = paso ligado**, hasta 32 pasos. Al apretar KEYBOARD otra vez, la secuencia empieza a sonar con el reloj (guárdala con S2/Record + nota). |
| 2 | Transpose | la tecla elige la transposición (C = 0 … B = +11) |
| 3 | Ajustes | **C = Note CV 0-10 V · C# = Note CV 0-5 V (1V/oct, por defecto)** (la verde marca cuál) · **B = Guardar** todo (escalas, banco S1, modo, slider). Las frases de S2 se guardan solas. |
| 4 | Modos | **C = Cuantizador+ · C# = Turing · D = Variaciones · D# = Arpegiador · E = Armonizador · F = Markov** |

## Modos nuevos (v0.5)
- **Arpegiador** (D#): Note CV elige la tónica y arpegia apilando terceras de tu escala. Slider en Notas = patrón (abajo del todo → arriba del todo: subir / bajar / ida y vuelta / azar). Longitud = cuántas notas tiene el arpegio. Necesita reloj.
- **Armonizador** (E): saca un intervalo de tu escala sobre lo que entra por Note CV. Slider en Notas elige: 3ª abajo, 3ª, 4ª, 5ª, 6ª, octava. Con reloj hace sample & hold; sin reloj sigue la entrada.
- **Markov** (F): escucha tu melodía de Note CV con cada pulso de reloj y aprende qué nota suele venir después de cuál. Slider en Notas abajo = sólo repite lo que entra (aprendiendo); al subirlo, cada vez más notas son inventadas con ese estilo. Se olvida al apagar.

## SLIDER (LEDs de modo slider)
El parámetro sólo cambia cuando mueves el slider después de cambiar de modo, así no salta.
| LED | Controla |
|---|---|
| ninguno | Notas (Cuantizador+) / probabilidad (Turing, Variaciones) |
| 1 | Portamento (hasta 2 s por octava) |
| 2 | Transponer −12 … +12 |
| 3 | Octava −2 … +2 |
| 4 | Rango: cuántas octavas recorre el slider en modo Notas (1 a 5) |
| 5 | Longitud 2 … 32 pasos: largo del bucle en Turing (se nota con probabilidad baja), Variaciones, notas del Arpegiador y pasos al guardar una frase. En Cuantizador+ no hace nada. |

## LEDs
- Verde = notas de la escala, parpadeando = preferida. Rojo = la nota que suena.
- LEDs de octava = octava de la salida.
- Tipo de escala: fijo = Major/Minor, parpadeando = S1. El otro LED de tipo parpadea mientras suena una frase de S2.

## Por confirmar
Si Major/Minor o S1/S2 salen cruzados, o el orden de los LEDs de modo no coincide con lo impreso en el panel, avísame y lo invierto.
