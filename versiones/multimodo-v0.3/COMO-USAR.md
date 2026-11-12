# QuantiZer osc[AV]lab multimodo v0.3

Instalar: copia `image.hex` a la raíz del USB (FAT32), enciende con **C** apretada y espera a que deje de parpadear REC.

## Botones
| Botón | Qué hace |
|---|---|
| **Major / Minor** | Pone escala mayor o menor. Luego aprieta una nota (antes de 4 s) para elegir la tónica; la tónica parpadea en rojo mientras espera. |
| **S1 / S2** | Bancos de 12 escalas propias. Luego aprieta una nota para elegir la ranura (C = 1 … B = 12). Scale CV mueve la ranura. |
| **KEYBOARD** | Cambia qué hacen las teclas de nota (ver abajo). |
| **SLIDER** | Cambia qué controla el slider (ver abajo). |
| **Record** | Off → Graba (LED fijo) → Reproduce (LED parpadea). Necesita reloj en Clock In. |
| **Reset** | Vuelve al paso 1 (igual que el jack Reset In). |
| **Clear** | Borra lo grabado y las variaciones. |
| **Force 0V** | Saca 0 V hasta que lo vuelvas a apretar. |

## KEYBOARD (LEDs 1-4 de modo teclado)
| LED | Modo | Teclas |
|---|---|---|
| ninguno | Editar escala | corta = nota sí/no · larga = nota preferida (parpadea) |
| 1 | Keys | tocas notas con el teclado (en Cuantizador+) |
| 2 | Transpose | la tecla elige la transposición (C = 0 … B = +11) |
| 3 | Ajustes | **B = Guardar** todo (escalas, bancos, modo, slider) |
| 4 | Modos | **C = Cuantizador+ · C# = Turing · D = Variaciones** |

## SLIDER (LEDs de modo slider)
El parámetro sólo cambia cuando mueves el slider después de cambiar de modo, así no salta.
| LED | Controla |
|---|---|
| ninguno | Notas (Cuantizador+) / probabilidad (Turing, Variaciones) |
| 1 | Portamento (hasta 2 s por octava) |
| 2 | Transponer −12 … +12 |
| 3 | Octava −2 … +2 |
| 4 | Rango: atenúa Note CV |
| 5 | Longitud 2 … 32 pasos (Record, Turing, Variaciones) |

## LEDs
- Verde = notas de la escala, parpadeando = preferida. Rojo = la nota que suena.
- LEDs de octava = octava de la salida.
- Tipo de escala: fijo = Major/Minor, parpadeando = S1/S2.

## Por confirmar
Si Major/Minor o S1/S2 salen cruzados, o el orden de los LEDs de modo no coincide con lo impreso en el panel, avísame y lo invierto.
