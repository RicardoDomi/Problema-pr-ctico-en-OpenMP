# Problema 4: cálculo de percentiles con MPI

Responsable: Ricardo Domínguez Alcalá.

El programa lee el archivo del proyecto, reparte los números entre los procesos y cuenta cuántas veces aparece cada valor. El maestro reúne esos conteos, forma el arreglo ordenado de menor a mayor y calcula los percentiles, los cuartiles y el rango intercuartílico (RIC). Este método de ordenamiento se llama Counting Sort.

Se usa MPI sin OpenMP ni CUDA. Los datos se guardan en arreglos dinámicos. Cada proceso genera su propio archivo de registro.

## Datos

Se utiliza `../10_millones_numeros.txt`, el mismo archivo de las otras versiones: 10,000,001 números entre 0 y 1,000,000. Se puede indicar otra ubicación con `--datos RUTA`.

SHA-256 del archivo oficial:

```text
d196c862346c11f190424798e3dbad52144a60c4e2e92663fd884e343de3cc8d
```

## Compilación

Se necesita un compilador C++17 y MPI:

```bash
make
```

También se puede indicar el compilador:

```bash
make CXX=/ruta/al/mpic++
```

En los equipos del grupo se puede usar `sh compilar.sh`, que selecciona la instalación MPI correspondiente.

## Prueba local

```bash
mpirun --oversubscribe --bind-to none -np 3 ./percentiles_mpi \
  --datos ../10_millones_numeros.txt --prueba-local --verificar
```

Esta opción prueba el programa con varios procesos en una computadora. No sustituye la prueba en red. `--verificar` compara todo el arreglo ordenado con `std::sort`, fuera del tiempo medido.

## Ejecución en red

La configuración acordada usa tres computadoras, con un proceso en cada una: Ricardo como maestro, Diego y kraata. La consigna pide cuatro o más; esta entrega debe declarar que se utilizan tres.

El programa comprueba que participen tres procesos con nombres de equipo distintos. El maestro también procesa una parte de los datos. Los ejecutables se compilan en cada computadora para su sistema y arquitectura.

Para la configuración Tailscale y SSH del grupo, instalar esta carpeta en `/Users/richard/mpi/proyecto-final/MPI`, con el archivo de datos a su lado. Desde la Mac Neo:

```bash
cd /Users/richard/mpi/proyecto-final/MPI
bash preparar-nodos.sh
bash ejecutar-tres.sh --verificar
```

Los scripts usan las rutas de instalación del grupo. El código C++ permite otras configuraciones compatibles de MPI. El archivo de datos solo se abre en el maestro.

## Menú

```text
1. Mostrar arreglo (primeros 20 valores)
2. Ordenar y calcular
3. Mostrar percentiles
4. Mostrar cuartiles
5. Mostrar resultados completos
6. Calcular RIC
7. Salir
```

Para la demostración, seleccionar `2`, `5`, `6` y `7`.

## Resultados verificados localmente

```text
P10 = 100157.00
P25 = 250171.00
P50 = 500286.00
P75 = 750225.00
P90 = 900042.00
P95 = 950070.90
Q1  = 250171.00
Q2  = 500286.00
Q3  = 750225.00
RIC = 500054.00
```

Los resultados se comprobaron con el archivo oficial y el arreglo completo coincidió con `std::sort`. La prueba en las tres computadoras, su tiempo y el video están pendientes.

## Tiempo de procesamiento

`MPI_Wtime` mide reparto de datos, conteo, comunicación, reconstrucción del arreglo ordenado, seis percentiles y sincronización final. Se toma el mayor tiempo registrado entre los procesos. No incluye lectura, reservas iniciales, logs, impresión, validación ni el cálculo posterior del RIC.

Para registrar varias ejecuciones:

```bash
bash ejecutar-tres.sh --batch --repeticiones 5 --verificar
```

Cada ejecución procesa la entrada original. Se muestra la mediana de los tiempos. Para completar el informe se usarán:

```text
Speedup observado = 1.428727 / tiempo_MPI
Eficiencia por proceso (%) = (speedup / 3) × 100
```

La referencia de 1.428727 segundos es la ejecución Secuencial del informe. Se comparan algoritmos y equipos diferentes; estos valores no miden por sí solos el efecto del paralelismo ni la utilización de CPU.

## Archivos de apoyo

- `hardware.sh`: registra las características del equipo sin números de serie.
- `preparar-nodos.sh`: copia las fuentes y compila en Diego y kraata; guarda respaldo si la carpeta ya existe.
- `ejecutar-tres.sh`: ejecuta desde Ricardo, comprueba el archivo oficial y reúne logs y hardware.
- `generar_comparativa.py`: prepara tablas, gráficas y texto para el informe a partir de una ejecución real de tres equipos. Requiere Python con matplotlib y rechaza pruebas locales.

No se incluyen binarios, copias del archivo de datos ni un video pendiente como si fueran evidencia final.
