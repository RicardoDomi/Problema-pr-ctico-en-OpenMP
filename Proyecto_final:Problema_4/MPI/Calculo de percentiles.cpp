// Proyecto final, problema 4: percentiles con MPI puro (sin OpenMP).
// Un proceso por computadora. Rank 0: Ricardo; rank 1: Diego; rank 2: kraata.
#include <mpi.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

template<class T> class Arreglo {
    T* p_;
public:
    explicit Arreglo(std::size_t n) : p_(new T[n ? n : 1]) {}
    ~Arreglo() { delete[] p_; }
    Arreglo(const Arreglo&) = delete;
    Arreglo& operator=(const Arreglo&) = delete;
    T* datos() { return p_; }
    const T* datos() const { return p_; }
    T& operator[](std::size_t i) { return p_[i]; }
    const T& operator[](std::size_t i) const { return p_[i]; }
};

std::string fecha() {
    const std::time_t ahora = std::time(nullptr);
    std::ostringstream s;
    s << std::put_time(std::localtime(&ahora), "%Y-%m-%d %H:%M:%S %Z");
    return s.str();
}

class Registro {
    std::ofstream archivo_;
    int rank_;
    std::string host_;
public:
    Registro(const std::string& carpeta, int rank, const std::string& host)
        : rank_(rank), host_(host) {
        std::filesystem::create_directories(carpeta);
        std::string seguro = host;
        for (char& c : seguro)
            if (c == '/' || c == '\\' || c == ' ') c = '_';
        archivo_.open(carpeta + "/log_equipo_" + seguro + "_nodo_" +
                      std::to_string(rank) + ".txt", std::ios::app);
        if (!archivo_) throw std::runtime_error("No se pudo abrir el log");
    }
    void escribir(const std::string& mensaje, bool pantalla = true) {
        const std::string linea = "[" + fecha() + "] [Equipo: " + host_ +
            "] [Rank: " + std::to_string(rank_) + "] " + mensaje;
        archivo_ << linea << '\n';
        archivo_.flush();
        if (!archivo_) throw std::runtime_error("Error al escribir el log");
        if (pantalla) std::cout << linea << std::endl;
    }
};

struct Opciones {
    std::string datos = "../10_millones_numeros.txt";
    std::string logs = "logs";
    bool batch = false;
    bool pruebaLocal = false;
    bool verificar = false;
    int repeticiones = 1;
};

Opciones argumentos(int argc, char** argv) {
    Opciones o;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if ((a == "--datos" || a == "--logs" || a == "--repeticiones") && i+1 < argc) {
            const std::string valor = argv[++i];
            if (a == "--datos") o.datos = valor;
            else if (a == "--logs") o.logs = valor;
            else {
                std::size_t fin = 0;
                o.repeticiones = std::stoi(valor, &fin);
                if (fin != valor.size() || o.repeticiones < 1 || o.repeticiones > 100)
                    throw std::runtime_error("Repeticiones: entero entre 1 y 100");
            }
        } else if (a == "--batch") o.batch = true;
        else if (a == "--prueba-local") o.pruebaLocal = true;
        else if (a == "--verificar") o.verificar = true;
        else throw std::runtime_error("Argumento invalido: " + a);
    }
    if (!o.batch && o.repeticiones != 1)
        throw std::runtime_error("--repeticiones requiere --batch");
    return o;
}

int contarDatos(const std::string& ruta) {
    std::ifstream f(ruta);
    if (!f) throw std::runtime_error("No se pudo abrir: " + ruta);
    long long n = 0;
    long long valor = 0;
    while (f >> valor) {
        if (valor < 0 || valor > 1000000)
            throw std::runtime_error("Dato fuera de 0..1000000");
        if (++n > INT_MAX) throw std::runtime_error("Se excede el limite de MPI_Scatterv");
    }
    if (!f.eof()) throw std::runtime_error("Archivo con datos invalidos");
    if (!n) throw std::runtime_error("Archivo vacio");
    return static_cast<int>(n);
}

double percentil(const int* datos, int n, int k) {
    // Misma formula N+1 de Secuencial, OpenMP y CUDA del proyecto.
    const double posicion = k * (n + 1.0) / 100.0;
    if (posicion <= 1) return datos[0];
    if (posicion >= n) return datos[n-1];
    const int indice = static_cast<int>(posicion);
    const double fraccion = posicion - indice;
    return datos[indice-1] + fraccion * (datos[indice] - datos[indice-1]);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank = 0, procesos = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &procesos);
    Arreglo<char> nombre(MPI_MAX_PROCESSOR_NAME);
    int longitud = 0;
    MPI_Get_processor_name(nombre.datos(), &longitud);
    const std::string host(nombre.datos(), longitud);
    try {
        const Opciones o = argumentos(argc, argv);
        Registro log(o.logs, rank, host);
        log.escribir("INICIO MPI puro; un hilo por proceso; " +
            std::string(o.pruebaLocal ? "PRUEBA LOCAL, NO EVIDENCIA DE RED" : "MODO TRES COMPUTADORAS"));
        log.escribir("Integrantes: Castolo Gonzales Jorge Natanael | Dominguez Alcala Ricardo | Silva Montes Diego Eduardo");

        // Detectar varias instancias en el mismo equipo en la ejecucion final.
        Arreglo<char> nombres(static_cast<std::size_t>(procesos)*MPI_MAX_PROCESSOR_NAME);
        std::fill(nombre.datos()+longitud, nombre.datos()+MPI_MAX_PROCESSOR_NAME, '\0');
        MPI_Allgather(nombre.datos(), MPI_MAX_PROCESSOR_NAME, MPI_CHAR,
                      nombres.datos(), MPI_MAX_PROCESSOR_NAME, MPI_CHAR, MPI_COMM_WORLD);
        if (!o.pruebaLocal) {
            if (procesos != 3) throw std::runtime_error("La prueba de red requiere exactamente 3 procesos");
            for (int i=0; i<procesos; ++i)
                for (int j=i+1; j<procesos; ++j)
                    if (std::string(nombres.datos()+i*MPI_MAX_PROCESSOR_NAME) ==
                        std::string(nombres.datos()+j*MPI_MAX_PROCESSOR_NAME))
                        throw std::runtime_error("Se requiere un proceso por equipo; host repetido");
        }
        if (rank == 0)
            for (int i=0; i<procesos; ++i)
                log.escribir("MAPA rank=" + std::to_string(i) + " equipo=" +
                    std::string(nombres.datos()+i*MPI_MAX_PROCESSOR_NAME));

        int n = rank == 0 ? contarDatos(o.datos) : 0;
        MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
        if (!o.pruebaLocal && n <= 10000000)
            throw std::runtime_error("La prueba final requiere mas de 10,000,000 datos");
        Arreglo<int> original(rank == 0 ? n : 0);
        Arreglo<int> ordenado(rank == 0 ? n : 0);
        if (rank == 0) {
            std::ifstream f(o.datos);
            for (int i=0; i<n; ++i) {
                if (!(f >> original[i]) || original[i] < 0 || original[i] > 1000000)
                    throw std::runtime_error("El archivo cambio o no se pudo leer completo");
            }
            std::string extra;
            if (f >> extra) throw std::runtime_error("El archivo cambio entre lecturas");
            log.escribir("DATOS N=" + std::to_string(n) + " archivo=" + o.datos);
        }
        Arreglo<int> cantidades(procesos), desplazamientos(procesos);
        int offset = 0;
        for (int r=0; r<procesos; ++r) {
            cantidades[r] = n/procesos + (r<n%procesos ? 1 : 0);
            desplazamientos[r] = offset;
            offset += cantidades[r];
        }
        Arreglo<int> bloque(cantidades[rank]);
        constexpr int RANGO = 1000001;
        Arreglo<int> frecuencias(RANGO), frecuenciasGlobales(rank == 0 ? RANGO : 0);
        Arreglo<double> tiempos(o.repeticiones), resultados(6);
        Arreglo<int> ks(6);
        ks[0]=10; ks[1]=25; ks[2]=50; ks[3]=75; ks[4]=90; ks[5]=95;
        bool calculado = false;
        double tiempoGlobal = 0;
        int ensayo = 0;
        bool salir = false;
        while (!salir) {
            int opcion = 7;
            if (o.batch) opcion = ensayo < o.repeticiones ? 2 : 7;
            else if (rank == 0) {
                log.escribir("MENU: 1 Mostrar arreglo | 2 Ordenar y calcular | 3 Percentiles | 4 Cuartiles | 5 Resultados | 6 RIC | 7 Salir");
                if (!(std::cin >> opcion)) {
                    if (!std::cin.eof()) {
                        std::cin.clear(); std::string ignorar; std::getline(std::cin, ignorar);
                        opcion = 0;
                    } else opcion = 7;
                }
            }
            MPI_Bcast(&opcion, 1, MPI_INT, 0, MPI_COMM_WORLD);
            if (opcion == 7) { salir = true; continue; }
            if (opcion == 2) {
                if (calculado && !o.batch) {
                    if (rank == 0) log.escribir("El arreglo ya esta ordenado");
                    continue;
                }
                // Fuera del cronometro: lectura, reservas, logs y validacion.
                MPI_Barrier(MPI_COMM_WORLD);
                const double inicio = MPI_Wtime();
                std::fill(frecuencias.datos(), frecuencias.datos()+RANGO, 0);
                MPI_Scatterv(original.datos(), cantidades.datos(), desplazamientos.datos(), MPI_INT,
                    bloque.datos(), cantidades[rank], MPI_INT, 0, MPI_COMM_WORLD);
                for (int i=0; i<cantidades[rank]; ++i) ++frecuencias[bloque[i]];
                MPI_Reduce(frecuencias.datos(), frecuenciasGlobales.datos(), RANGO,
                           MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
                if (rank == 0) {
                    int posicion = 0;
                    for (int v=0; v<RANGO; ++v) {
                        const int fin = posicion + frecuenciasGlobales[v];
                        std::fill(ordenado.datos()+posicion, ordenado.datos()+fin, v);
                        posicion = fin;
                    }
                    for (int i=0; i<6; ++i) resultados[i] = percentil(ordenado.datos(), n, ks[i]);
                }
                MPI_Barrier(MPI_COMM_WORLD);
                const double duracion = MPI_Wtime()-inicio;
                MPI_Reduce(&duracion, &tiempoGlobal, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
                calculado = true;
                ++ensayo;
                log.escribir("BLOQUE ensayo=" + std::to_string(ensayo) + " inicio=" +
                    std::to_string(desplazamientos[rank]) + " elementos=" +
                    std::to_string(cantidades[rank]) + " segundos_locales=" + std::to_string(duracion));
                if (rank == 0) {
                    if (!std::is_sorted(ordenado.datos(), ordenado.datos()+n))
                        throw std::runtime_error("El resultado no esta ordenado");
                    long long total=0;
                    for (int v=0; v<RANGO; ++v) total+=frecuenciasGlobales[v];
                    if (total!=n) throw std::runtime_error("No se conserva la cantidad de elementos");
                    if (o.verificar) {
                        Arreglo<int> referencia(n);
                        std::copy(original.datos(), original.datos()+n, referencia.datos());
                        std::sort(referencia.datos(), referencia.datos()+n);
                        if (!std::equal(referencia.datos(), referencia.datos()+n, ordenado.datos()))
                            throw std::runtime_error("El resultado MPI difiere de std::sort");
                        log.escribir("VALIDACION: arreglo completo identico a std::sort (fuera del cronometro)");
                    }
                    tiempos[ensayo-1]=tiempoGlobal;
                    std::ostringstream s;
                    s << std::fixed << std::setprecision(9) << "MEDICION ensayo=" << ensayo
                      << " N=" << n << " procesos=" << procesos << " tiempo_s=" << tiempoGlobal;
                    if (!o.pruebaLocal) {
                        const double speedup=1.428727/tiempoGlobal;
                        s << " speedup_observado=" << speedup
                          << " eficiencia_por_proceso_pct=" << 100.0*speedup/procesos;
                    } else s << " CLASIFICACION=PRUEBA_LOCAL";
                    log.escribir(s.str());
                }
            }
            if (rank == 0) {
                if (opcion == 1) {
                    std::ostringstream s; s << "Primeros " << std::min(n,20) << ": ";
                    const int* a=calculado ? ordenado.datos() : original.datos();
                    for (int i=0; i<std::min(n,20); ++i) s << a[i] << ' ';
                    log.escribir(s.str());
                } else if (opcion >=3 && opcion<=6 && !calculado) {
                    log.escribir("Primero debes ordenar el arreglo (opcion 2)");
                } else if ((opcion>=3 && opcion<=6) || (opcion==2 && o.batch)) {
                    if (opcion==3 || opcion==5 || o.batch)
                        for (int i=0; i<6; ++i) {
                            std::ostringstream s; s << std::fixed << std::setprecision(2)
                                << "P" << ks[i] << " = " << resultados[i]; log.escribir(s.str());
                        }
                    if (opcion==4 || opcion==5 || o.batch) {
                        std::ostringstream s; s << std::fixed << std::setprecision(2)
                            << "Q1 = " << resultados[1] << " Q2 = " << resultados[2]
                            << " Q3 = " << resultados[3]; log.escribir(s.str());
                    }
                    if (opcion==6 || opcion==5 || o.batch) {
                        std::ostringstream s; s << std::fixed << std::setprecision(2)
                            << "RIC = " << resultados[3]-resultados[1]; log.escribir(s.str());
                    }
                } else if (opcion<1 || opcion>7) log.escribir("Opcion no valida");
            }
        }
        if (rank==0 && o.batch && ensayo>0) {
            std::sort(tiempos.datos(), tiempos.datos()+ensayo);
            const double mediana = ensayo%2 ? tiempos[ensayo/2] :
                (tiempos[ensayo/2-1]+tiempos[ensayo/2])/2;
            std::ostringstream s;
            s << std::fixed << std::setprecision(9) << "RESUMEN repeticiones=" << ensayo
              << " mediana_s=" << mediana << " minimo_s=" << tiempos[0]
              << " maximo_s=" << tiempos[ensayo-1]; log.escribir(s.str());
        }
        log.escribir("FIN correcto; recursos administrados mediante destructores");
    } catch (const std::exception& e) {
        std::cerr << "ERROR equipo=" << host << " rank=" << rank << ": " << e.what() << std::endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
    // Destructores del programa finalizados antes de cerrar MPI.
    MPI_Finalize();
    return 0;
}
