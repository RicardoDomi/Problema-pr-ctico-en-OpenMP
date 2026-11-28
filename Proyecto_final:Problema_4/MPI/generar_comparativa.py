"""Genera insumos para el PDF a partir de una sesion real de tres computadoras.

Uso: python3 generar_comparativa.py evidencias/red-FECHA
Requiere matplotlib. No acepta registros de pruebas locales.
"""
import argparse
from pathlib import Path
import re
import statistics


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sesion', type=Path)
    parser.add_argument('--youtube', default='Pendiente de grabacion y publicacion')
    args = parser.parse_args()
    sesion = args.sesion.resolve()
    log = (sesion / 'ejecucion.log').read_text()
    if 'PRUEBA_LOCAL' in log or 'PRUEBA LOCAL' in log:
        raise ValueError('Una prueba local no es evidencia de tres computadoras')
    if 'ERROR' in log or 'FIN correcto' not in log:
        raise ValueError('La sesion no esta completa o contiene errores')
    mapa = dict(re.findall(r'MAPA rank=(\d+) equipo=(\S+)', log))
    if set(mapa) != {'0', '1', '2'} or len(set(mapa.values())) != 3:
        raise ValueError('Falta evidencia de tres hosts distintos')
    hash_oficial = 'd196c862346c11f190424798e3dbad52144a60c4e2e92663fd884e343de3cc8d'
    if hash_oficial not in (sesion / 'datos.txt').read_text():
        raise ValueError('Falta la huella del archivo oficial')
    mediciones = re.findall(r'MEDICION ensayo=(\d+) N=(\d+) procesos=(\d+) tiempo_s=([\d.]+)', log)
    if not mediciones:
        raise ValueError('No hay tiempos medidos')
    if any(int(n) != 10000001 or int(p) != 3 or float(t) <= 0 for _, n, p, t in mediciones):
        raise ValueError('N, procesos o tiempo invalidos')
    tiempo = statistics.median(float(t) for _, _, _, t in mediciones)
    esperados = {10: 100157.0, 25: 250171.0, 50: 500286.0,
                 75: 750225.0, 90: 900042.0, 95: 950070.9}
    encontrados = dict((int(k), float(v)) for k, v in re.findall(r'\] P(\d+) = ([\d.]+)', log))
    if encontrados != esperados or 'RIC = 500054.00' not in log:
        raise ValueError('No coinciden los resultados con el archivo oficial')
    t_sec, t_omp, t_cuda = 1.428727, 0.132689, 0.015472
    speedup = t_sec / tiempo
    eficiencia = speedup / 3 * 100
    salida = sesion / 'para-pdf'
    salida.mkdir(exist_ok=True)
    tabla = (
        'Modalidad | Tiempo (s) | Recursos | Speedup observado | Eficiencia (%)\n'
        f'Secuencial | {t_sec:.9f} | 1 hilo CPU | 1.000000 | 100.000000\n'
        f'OpenMP | {t_omp:.9f} | 12 hilos CPU | {t_sec/t_omp:.6f} | {t_sec/t_omp/12*100:.6f}\n'
        f'MPI | {tiempo:.9f} | 3 procesos / 3 equipos | {speedup:.6f} | {eficiencia:.6f}\n'
        f'CUDA | {t_cuda:.9f} | 1 GPU Tesla T4 | {t_sec/t_cuda:.6f} | No comparable con CPU\n'
    )
    equivalencia = 'Resultado | Secuencial | OpenMP | MPI | CUDA\n'
    for k, valor in esperados.items():
        equivalencia += f'P{k} | ' + ' | '.join([f'{valor:.2f}'] * 4) + '\n'
    for etiqueta, valor in [('Q1', 250171), ('Q2', 500286), ('Q3', 750225), ('RIC', 500054)]:
        equivalencia += etiqueta + ' | ' + ' | '.join([f'{valor:.2f}'] * 4) + '\n'
    hardware = ''
    for equipo in ('ricardo', 'diego', 'kraata'):
        archivo = sesion / f'hardware-{equipo}.txt'
        if not archivo.exists():
            raise ValueError(f'Falta inventario de {equipo}')
        hardware += f'\nHARDWARE {equipo.upper()}\n' + archivo.read_text() + '\n'
    detalle = (
        'INSUMOS PARA ACTUALIZAR EL PDF — MODULO MPI\n\n'
        'Responsable: Ricardo Dominguez Alcala.\n'
        'Configuracion acordada: tres computadoras, un proceso por equipo. '
        'Se debe cambiar la indicacion previa de cuatro computadoras en el documento.\n'
        + '\n'.join(f'Rank {r}: {mapa[r]}' for r in ('0', '1', '2')) + '\n\n'
        '6.2 Diseno: Counting Sort distribuido, con MPI_Scatterv de los datos, conteo local '
        'de frecuencias y MPI_Reduce con MPI_SUM. El maestro reconstruye el arreglo global '
        'y calcula percentiles mediante interpolacion k*(N+1)/100. '
        'Rank 0 tambien cuenta su bloque; existe computo local en todos los equipos.\n\n'
        '6.4 Medicion: MPI_Wtime desde la inicializacion del histograma hasta la barrera '
        'posterior a la reconstruccion y los seis percentiles. Se incluye comunicacion; '
        'se excluyen lectura, reservas iniciales, logs, impresion, validacion y RIC. '
        'Se toma el maximo de duraciones locales, sin restar relojes de equipos distintos.\n\n'
        f'6.5 N=10,000,001. Tiempo representativo: mediana de {len(mediciones)} '
        f'ejecuciones = {tiempo:.9f} s.\n'
        f'Speedup observado = 1.428727 / {tiempo:.9f} = {speedup:.6f}.\n'
        f'Eficiencia por proceso = ({speedup:.6f}/3)*100 = {eficiencia:.6f}%.\n\n'
        '8.1 TABLA DE RENDIMIENTO\n' + tabla + '\n8.2 EQUIVALENCIA\n' + equivalencia + '\n'
        '9. CONCLUSIONES GENERALES\n'
        'Las cuatro modalidades obtuvieron los mismos seis percentiles, tres cuartiles '
        'y RIC utilizando el archivo oficial. MPI distribuyo el conteo entre tres '
        'computadoras y consolido el ordenamiento en el maestro. '
        f'La medicion MPI fue {tiempo:.9f} s, frente a 1.428727 s en Secuencial, '
        '0.132689 s en OpenMP y 0.015472 s en CUDA. '
        'El menor tiempo observado corresponde a ' + min(
            [('Secuencial', t_sec), ('OpenMP', t_omp), ('MPI', tiempo), ('CUDA', t_cuda)],
            key=lambda par: par[1])[0] + '. '
        'Las razones de tiempos comparan algoritmos y hardware diferentes: std::sort, '
        'Counting Sort y Thrust. No permiten atribuir todas las diferencias al paralelismo. '
        'La comunicacion por red y la reconstruccion centralizada forman parte del costo MPI. '
        'La eficiencia calculada por proceso no mide utilizacion fisica de CPU y puede superar '
        '100% por la distinta complejidad algoritmica y los distintos equipos. '
        'CUDA incluye RIC en su cronometro, a diferencia de las otras modalidades.\n\n'
        '6.6 GitHub: https://github.com/RicardoDomi/Problema-pr-ctico-en-OpenMP/tree/main/Proyecto_final%3AProblema_4/MPI\n'
        '(Confirmar que el nuevo codigo se haya publicado antes de entregar.)\n'
        f'YouTube: {args.youtube}\n\n'
        'Capturas y video: adjuntar evidencia real del mapa de nodos, resultados, tiempos '
        'y hardware; estos archivos no sustituyen las capturas de pantalla.\n'
        + hardware
    )
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    nombres = ['Secuencial', 'OpenMP', 'MPI', 'CUDA']
    valores = [t_sec, t_omp, tiempo, t_cuda]
    colores = ['#64748b', '#2563eb', '#08916b', '#d97706']
    for archivo, datos, titulo, etiqueta in (
        ('grafica-1-tiempos.png', valores, 'Tiempos de procesamiento registrados', 'Tiempo (segundos)'),
        ('grafica-2-speedup.png', [t_sec/v for v in valores], 'Speedup observado respecto a Secuencial', 'Speedup (veces)')
    ):
        fig, ax = plt.subplots(figsize=(8, 4.8), layout='constrained')
        barras = ax.barh(nombres, datos, color=colores)
        ax.invert_yaxis()
        ax.set_xlabel(etiqueta)
        ax.set_title(titulo)
        ax.set_xlim(0, max(datos)*1.25)
        ax.bar_label(barras, labels=[f'{v:.6f}' for v in datos], padding=5)
        fig.text(0.02, 0.005, 'Distintos algoritmos y equipos; MPI: 3 procesos / 3 computadoras.', fontsize=8)
        fig.savefig(salida/archivo, dpi=180)
        plt.close(fig)
    (salida/'resultados_para_pdf.txt').write_text(detalle)
    print(f'Insumos reales para el PDF: {salida}')


if __name__ == '__main__':
    main()
