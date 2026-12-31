# LECC RMS Automation
1. Pon el plugin en la voz (antes del Fruity Balance). Reproduce en modo SONG desde el inicio y pulsa Stop.
2. EXPORTAR AUTOMATIZACIÓN guarda `.mid` (curva) y `.csv` (tiempo, dB, % del knob).
3. En FL: patrón vacío, clic derecho en el volumen de Fruity Balance > Edit events >
   menú > File > Import MIDI (Ctrl+M). Coloca el patrón al inicio de la canción, con el mismo tempo.
   Opcional: menú > Edit > Turn into Automation Clip.
4. Calibración: `Documentos/LECC/calibracion.txt`, una línea "porcentaje dB" por punto, en orden creciente.
   El valor inicial (0 = -24 dB, 100 = +24 dB) es PROVISIONAL.

COPIAR AUTOMATIZACIÓN copia la lista de vocales como texto (FL no la pega como automatización).
Lee hasta 10 minutos. La lectura no se guarda con el proyecto.
