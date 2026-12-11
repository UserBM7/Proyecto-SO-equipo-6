#include <iostream>
#include <cstdio>// printf
#include <cstdlib>// rand, srand, strtol
#include <ctime>// time (para sembrar rand)
#include <cerrno>// errno (detectar numeros demasiado grandes)
#include <climits>// INT_MAX (cuanto del sistema sin limite superior)
#include <string>
#include <vector>// memoria y procesos (arreglos dinamicos)
#include <deque>// cola de Round Robin (se saca por el frente, se mete por atras)
#include <conio.h>// _kbhit, _getch (teclado sin Enter, solo Windows)
#include <windows.h> 

using namespace std;

// CONSTANTES Y ESTRUCTURAS
const int PEOR_AJUSTE = 1;
const int BUDDY_SYSTEM = 2;
const int TAMANO_MINIMO_BUDDY = 32;// tamano minimo de split (KB)
const int TECLA_ESC = 27;// codigo de la tecla ESC

// Un proceso del simulador [Id, tamano, cuanto]
struct Proceso {
    int id;// numero de proceso 
    int tamano_pedido;// KB de memoria que pide
    int cuanto_restante;// unidades de CPU que todavia le faltan
    int tiempo_llegada;// valor del reloj cuando fue generado
    int tiempo_fin;// valor del reloj cuando termino (-1 = aun no termina)
};


struct Bloque {
    int direccion;// donde empieza el bloque (KB)
    int tamano;// tamano del bloque (KB)
    int id_proceso;// 0 = hueco libre
};

// Parametros que el usuario elige al inicio
struct Configuracion {
    int memoria_total_kb;
    int algoritmo;// PEOR_AJUSTE o BUDDY_SYSTEM
    int cuanto_sistema;// quantum de Round Robin (cualquier entero positivo)
    int tamano_maximo_proceso;
    int cuanto_maximo_proceso; // los cuantos de proceso van de 1 a este valor
    int retardo_ms;// ms de espera entre ciclos (velocidad)
};



struct Simulador {
    Configuracion configuracion;
    vector<Bloque> memoria;// vector de tipo bloque llamado memoria 
    vector<Proceso> procesos;// procesos[id - 1]
    deque<int> cola_round_robin;// guarda posiciones dentro de procesos 
    int indice_en_espera;// -1 si nadie espera memoria
    int reloj;// tiempo simulado de CPU
    int procesos_atendidos;// procesos 
    bool salir;// true = el usuario presiono Q o ESC

    int direccion_primer_split;
    bool primer_split_hecho;
};

// PROTOTIPOS
int leerEntero(string mensaje, int minimo, int maximo);
Configuracion pedirConfiguracion();
void inicializarSimulador(Simulador &simulador, Configuracion configuracion);
int generarProceso(Simulador &simulador);
int siguientePotenciaDeDos(int tamano);
bool asignarPeorAjuste(Simulador &simulador, Proceso &proceso);
bool asignarBuddy(Simulador &simulador, Proceso &proceso);
bool colocarEnMemoria(Simulador &simulador, int indice_proceso);
int liberarMemoria(Simulador &simulador, int id_proceso);
bool condensarHuecos(Simulador &simulador);
bool fusionarBuddies(Simulador &simulador, int posicion_bloque);
void atenderRoundRobin(Simulador &simulador);
void ejecutarCiclo(Simulador &simulador);
int buscarBloqueDeProceso(Simulador &simulador, int id_proceso);
void imprimirBloque(Simulador &simulador, Bloque bloque, bool resaltado = false);
void imprimirProceso(Simulador &simulador, int indice_proceso);
void imprimirMemoria(Simulador &simulador, int buddy1 = -1, int buddy2 = -1);
void imprimirColaRoundRobin(Simulador &simulador);
void imprimirEstadisticas(Simulador &simulador);
void esperarSiguienteCiclo(Simulador &simulador);
void revisarTeclado(Simulador &simulador);

// PROGRAMA PRINCIPAL
int main(void) {
    srand(time(NULL));//inicializar el srand
    Simulador simulador;
    Configuracion configuracion = pedirConfiguracion();
    inicializarSimulador(simulador, configuracion);

    printf("\nControles: [+] mas rapido   [-] mas lento   [Q] o [ESC] terminar\n\n");
    imprimirMemoria(simulador);// salida inicial en formato [0,4096,0]

    
    while (!simulador.salir) {
        ejecutarCiclo(simulador);
        esperarSiguienteCiclo(simulador);
    }
    imprimirEstadisticas(simulador);

    // Evita que la ventana se cierre antes de poder leer las estadisticas
    while (_kbhit()) {
        _getch();// descarta teclas pendientes
    }
    _getch();
    return 0;
}

// IMPLEMENTACION de la CONFIGURACION
// Pide un entero validado en el rango [minimo, maximo] 
//usamos el entero INT_MAX para poder usar el valor entero mas grande posible  (2,147,483,647)
int leerEntero(string mensaje, int minimo, int maximo) {
    string linea;
    while (true) {
        printf("%s", mensaje.c_str());
        if (!getline(cin, linea)) {
            exit(1);// se cerro la entrada, ya no se pueden pedir datos
        }
        const char *inicio = linea.c_str();
        char *fin;
        errno = 0;
        long valor = strtol(inicio, &fin, 10);// convierte texto a numero; "fin" queda donde dejo de leer
        while (*fin == ' ' || *fin == '\t' || *fin == '\r') {
            fin++;// se permiten espacios al final
        }
        bool es_entero = fin != inicio && *fin == '\0' && errno != ERANGE;
        if (es_entero && valor >= minimo && valor <= maximo) {
            return (int)valor;
        }
        if (maximo == INT_MAX) {
            printf("  Valor invalido. Debe ser un numero entero mayor o igual a %d.\n", minimo);
        } else {
            printf("  Valor invalido. Debe ser un numero entero entre %d y %d.\n", minimo, maximo);
        }
    }
}

// Menu principal
Configuracion pedirConfiguracion() {
    Configuracion configuracion;
    printf("=========================================================\n");
    printf("  SIMULADOR DE MEMORIA Y PLANIFICACION (Round Robin)\n");
    printf("  Equipo 6: Peor Ajuste + Buddy System\n");
    printf("=========================================================\n");

    //seleccion de la colocacion
    printf("Algoritmo de colocacion:\n");
    printf("1) Peor ajuste\n");
    printf("2) Buddy System\n");
    configuracion.algoritmo = leerEntero("Opcion: ", 1, 2);

    //seleccion del tamaño total de memoria
    printf("Tamano de la memoria:\n");
    printf("1) 1 MB (1024 KB)\n");
    printf("2) 4 MB (4096 KB)\n");
    printf("3) 8 MB (8192 KB)\n");

    int opcion_memoria = leerEntero("Opcion: ", 1, 3);
    int tamanos_memoria[3] = {1024, 4096, 8192};// en KB (todos potencias de 2 que es  requisito de buddy)
    configuracion.memoria_total_kb = tamanos_memoria[opcion_memoria - 1];

    // Sin limite superior ya que puede leer cualquier entero positivo
    configuracion.cuanto_sistema = leerEntero("Cuanto del sistema (entero positivo): ", 1, INT_MAX);
    // Un proceso no puede pedir mas que toda la memoria
    configuracion.tamano_maximo_proceso = leerEntero("Tamano maximo de un proceso en KB: ", 1, configuracion.memoria_total_kb);
    configuracion.cuanto_maximo_proceso = leerEntero("Cuanto maximo de un proceso (entero positivo): ", 1, INT_MAX);

    printf("Velocidad inicial (se cambia con + y - durante la simulacion):\n  1) Lenta\n  2) Normal\n  3) Rapida\n");
    int opcion_velocidad = leerEntero("Opcion: ", 1, 3);
    int retardos[3] = {2000, 800, 200};// ms de espera entre ciclos
    configuracion.retardo_ms = retardos[opcion_velocidad - 1];
    return configuracion;
}

// Deja el simulador en su estado inicial toda la memoria es UN solo hueco libre.
void inicializarSimulador(Simulador &simulador, Configuracion configuracion) {
    simulador.configuracion = configuracion;
    simulador.memoria.clear();
    // [direccion, tamano, id_proceso] hueco de toda la memoria en dir 0
    Bloque memoria_completa = {0, configuracion.memoria_total_kb, 0};
    simulador.memoria.push_back(memoria_completa);
    simulador.procesos.clear();
    simulador.cola_round_robin.clear();
    simulador.indice_en_espera = -1;
    simulador.reloj = 0;
    simulador.procesos_atendidos = 0;
    simulador.salir = false;

    simulador.direccion_primer_split = -1;
    simulador.primer_split_hecho = false;
}

// Crea un proceso aleatorio y lo guarda. Devuelve su POSICION en el vector
int generarProceso(Simulador &simulador) {
    Proceso nuevo;
    nuevo.id = (int)simulador.procesos.size() + 1;// ids desde 1
    // 1 + rand() % N numero aleatorio entre 1 y N
    nuevo.tamano_pedido = 1 + rand() % simulador.configuracion.tamano_maximo_proceso;
    nuevo.cuanto_restante = 1 + rand() % simulador.configuracion.cuanto_maximo_proceso;
    nuevo.tiempo_llegada = simulador.reloj;
    nuevo.tiempo_fin = -1; // -1 = todavia no termina
    simulador.procesos.push_back(nuevo);
    return (int)simulador.procesos.size() - 1;
}

// IMPLEMENTACION la colocacion de la memoria 
// 
bool colocarEnMemoria(Simulador &simulador, int indice_proceso) {
    Proceso &proceso = simulador.procesos[indice_proceso];
    if (simulador.configuracion.algoritmo == PEOR_AJUSTE) {
        return asignarPeorAjuste(simulador, proceso);
    }
    return asignarBuddy(simulador, proceso);
}

// PEOR AJUSTE: de todos los huecos donde cabe el proceso, elige el MAS GRANDE

bool asignarPeorAjuste(Simulador &simulador, Proceso &proceso) {
    int posicion_elegida = -1;// -1 = todavia no se encontro hueco
    for (int i = 0; i < (int)simulador.memoria.size(); i++) {
        Bloque &bloque = simulador.memoria[i];
        if (bloque.id_proceso != 0) {
            continue;// bloque ocupado: se ignora
        }
        if (bloque.tamano >= proceso.tamano_pedido) {
            // Me quedo con el mayor: si es el primero que cabe, o es mas grande que el elegido
            if (posicion_elegida == -1 || bloque.tamano > simulador.memoria[posicion_elegida].tamano) {
                posicion_elegida = i;
            }
        }
    }
    if (posicion_elegida == -1) {
        return false;// ningun hueco alcanza
    }
    Bloque hueco = simulador.memoria[posicion_elegida];// copia del hueco original

    // El hueco se convierte en un bloque ocupado del tamano EXACTO pedido
    Bloque ocupado = {hueco.direccion, proceso.tamano_pedido, proceso.id};
    simulador.memoria[posicion_elegida] = ocupado;
    // y si sobro espacio, se crea un nuevo hueco justo despues con lo restante
    if (hueco.tamano > proceso.tamano_pedido) {
        Bloque sobrante = {hueco.direccion + proceso.tamano_pedido, hueco.tamano - proceso.tamano_pedido, 0};
        simulador.memoria.insert(simulador.memoria.begin() + posicion_elegida + 1, sobrante);
    }
    return true;
}

// Redondea hacia arriba a la siguiente potencia de 2 (minimo 32 KB)
int siguientePotenciaDeDos(int tamano) {
    int potencia = TAMANO_MINIMO_BUDDY;
    while (potencia < tamano) {
        potencia = potencia * 2;
    }
    return potencia;
}

// BUDDY SYSTEM: los bloques solo pueden medir potencias de 2 

bool asignarBuddy(Simulador &simulador, Proceso &proceso) {
    int tamano_necesario = siguientePotenciaDeDos(proceso.tamano_pedido);
    int posicion_elegida = -1;
    // El hueco libre de menor tamano que todavia cabe
    for (int i = 0; i < (int)simulador.memoria.size(); i++) {
        Bloque &bloque = simulador.memoria[i];
        if (bloque.id_proceso == 0 && bloque.tamano >= tamano_necesario) {
            if (posicion_elegida == -1 || bloque.tamano < simulador.memoria[posicion_elegida].tamano) {
                posicion_elegida = i;
            }
        }
    }
    if (posicion_elegida == -1) {
        return false;
    }
    // Split: se parte a la mitad hasta llegar al tamano necesario (minimo 32 KB
    while (simulador.memoria[posicion_elegida].tamano > tamano_necesario) {
        Bloque actual = simulador.memoria[posicion_elegida];
        int mitad = actual.tamano / 2;

        // Guardar la direccion del primer split de toda la simulacion
        if (!simulador.primer_split_hecho) {
            simulador.direccion_primer_split = actual.direccion + mitad;
            simulador.primer_split_hecho = true;
        }

        Bloque izquierdo = {actual.direccion, mitad, 0};
        Bloque derecho = {actual.direccion + mitad, mitad, 0};

        simulador.memoria[posicion_elegida] = izquierdo;

        simulador.memoria.insert(
            simulador.memoria.begin() + posicion_elegida + 1,
            derecho
        );
    }
    // Ya tiene el tamano justo y lo marcamos com ocupado 
    simulador.memoria[posicion_elegida].id_proceso = proceso.id;
    return true;
}



// Busca en que posicion de la memoria esta el bloque de un proceso y  si no esta ponemos menos uno -1
int buscarBloqueDeProceso(Simulador &simulador, int id_proceso) {
    for (int i = 0; i < (int)simulador.memoria.size(); i++) {
        if (simulador.memoria[i].id_proceso == id_proceso) {
            return i;
        }
    }
    return -1;
}

// Marca el bloque del proceso como libre y Devuelve su posicion
int liberarMemoria(Simulador &simulador, int id_proceso) {
    int posicion = buscarBloqueDeProceso(simulador, id_proceso);
    if (posicion != -1) {
        simulador.memoria[posicion].id_proceso = 0;
    }
    return posicion;
}

//union de huecos 
bool condensarHuecos(Simulador &simulador) {
    bool hubo_union = false;
    int i = 0;
    while (i + 1 < (int)simulador.memoria.size()) {
        if (simulador.memoria[i].id_proceso == 0 && simulador.memoria[i + 1].id_proceso == 0) {
            simulador.memoria[i].tamano += simulador.memoria[i + 1].tamano;// absorbe al vecino
            simulador.memoria.erase(simulador.memoria.begin() + i + 1);// elimina al vecino
            hubo_union = true;
            // NO se avanza i, el nuevo hueco podria tener otro hueco libre a su lado
        } else {
            i++;
        }
    }
    return hubo_union;
}


bool fusionarBuddies(Simulador &simulador, int posicion_bloque) {
    bool hubo_fusion = false;
    bool impresion_hecha = false;

    while (true) {
        Bloque actual = simulador.memoria[posicion_bloque];

        if (actual.tamano == simulador.configuracion.memoria_total_kb) {
            break;
        }

        int direccion_buddy = actual.direccion ^ actual.tamano;
        int posicion_buddy = -1;

        for (int i = 0; i < (int)simulador.memoria.size(); i++) {
            if (simulador.memoria[i].direccion == direccion_buddy &&
                simulador.memoria[i].tamano == actual.tamano) {
                posicion_buddy = i;
                break;
            }
        }

        if (posicion_buddy == -1) {
            break;
        }

        if (simulador.memoria[posicion_buddy].id_proceso != 0) {
            break;
        }

        // Imprimir una sola vez, antes de comenzar las fusiones
        if (!impresion_hecha) {
            printf("Fusionando buddies:\n");
            imprimirMemoria(simulador, posicion_bloque, posicion_buddy);
            impresion_hecha = true;
        }

        int posicion_izquierda =
            posicion_bloque < posicion_buddy ? posicion_bloque : posicion_buddy;

        simulador.memoria[posicion_izquierda].tamano = actual.tamano * 2;

        simulador.memoria.erase(
            simulador.memoria.begin() + posicion_izquierda + 1
        );

        posicion_bloque = posicion_izquierda;
        hubo_fusion = true;
    }

    return hubo_fusion;
}


void atenderRoundRobin(Simulador &simulador) {
    if (simulador.cola_round_robin.empty()) {
        return;
    }
    int indice = simulador.cola_round_robin.front();// el primero de la fila
    simulador.cola_round_robin.pop_front();// sale de la cola
    Proceso &proceso = simulador.procesos[indice];

    printf("Atendiendo proceso ");
    imprimirProceso(simulador, indice);
    printf("\n");

    // Usa el menor entre lo que le falta y el cuanto (si le falta poco, no gasta todo el cuanto)
    int cuanto_usado = proceso.cuanto_restante < simulador.configuracion.cuanto_sistema? proceso.cuanto_restante : simulador.configuracion.cuanto_sistema;
    proceso.cuanto_restante -= cuanto_usado;
    simulador.reloj += cuanto_usado;// el reloj avanza solo cuando el CPU trabaja

    if (proceso.cuanto_restante > 0) {
        // No termino: regresa al FINAL de la cola (esto es lo que hace round robin como no rermino se regresa y se regresara hasta que acabe
        simulador.cola_round_robin.push_back(indice);
    }
    printf("Lista RR ");
    imprimirColaRoundRobin(simulador);

    if (proceso.cuanto_restante > 0) {
        imprimirMemoria(simulador);// impresion final de ciclo
        return;
    }

    // Termino se registra su hora de fin y se libera su memoria
    proceso.tiempo_fin = simulador.reloj;
    simulador.procesos_atendidos++;
    printf("Descargando proceso ");
    imprimirProceso(simulador, indice);
    printf("\n");
    int posicion = liberarMemoria(simulador, proceso.id);

    if (simulador.configuracion.algoritmo == PEOR_AJUSTE) {

        bool hubo_cambio = condensarHuecos(simulador);

        if (hubo_cambio) {
            printf("Condensando huecos\n");
        }

        imprimirMemoria(simulador);

    } else {

        bool hubo_fusion = fusionarBuddies(simulador, posicion);

        // Si hubo fusion se muestra como quedo la memoria despues de juntar los buddies
        if (hubo_fusion) {
            printf("Memoria despues de la fusion:\n");
        }
        imprimirMemoria(simulador);
    }
}

// ejecutar un ciclo completo
void ejecutarCiclo(Simulador &simulador) {
    printf("\n");

    int indice;
    bool estaba_pendiente = simulador.indice_en_espera != -1;
    if (estaba_pendiente) {
        // Si un proceso no cupo antes, NO se crea uno nuevo: se reintenta el mismo.
        indice = simulador.indice_en_espera;
    } else {
        indice = generarProceso(simulador);
    }

    //se pone de color rojo cuando no cabe y se mantiene ahi, se hace verde hasta que quepa
    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    GetConsoleScreenBufferInfo(consola, &info);
    WORD color_original = info.wAttributes;

    if (colocarEnMemoria(simulador, indice)) {
        simulador.indice_en_espera = -1;// ya nadie espera
        simulador.cola_round_robin.push_back(indice);// entra a la cola del CPU
        printf("Entra Proceso ");
        if (estaba_pendiente) {
            fflush(stdout);
            SetConsoleTextAttribute(consola, FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        }
        imprimirProceso(simulador, indice);
        fflush(stdout);
        SetConsoleTextAttribute(consola, color_original);
        printf("\n");
        imprimirMemoria(simulador);
    } else {
        simulador.indice_en_espera = indice;// se queda esperando memoria
        fflush(stdout);
        SetConsoleTextAttribute(consola, FOREGROUND_RED | FOREGROUND_INTENSITY);
        printf("Pendiente ");
        imprimirProceso(simulador, indice);
        printf("\n");
        fflush(stdout);
        SetConsoleTextAttribute(consola, color_original);
    }

    atenderRoundRobin(simulador);
}

// implementacion de la impresion de los bloques 

// Formato  [Id,tamano,cuanto]   hueco: [0,tamano,0]
void imprimirBloque(Simulador &simulador, Bloque bloque, bool resaltado) {
    if (bloque.id_proceso == 0) {
        // verde si es un buddy que se va a fusionar, amarillo si es un hueco normal
        cout << (resaltado ? "\033[92m" : "\033[33m");
        printf("[0,%d,0]", bloque.tamano);
        cout << "\033[0m";
        return;
    }
    Proceso &proceso = simulador.procesos[bloque.id_proceso - 1];// id - 1 = posicion en el vector
    printf("[%d,%d,%d]", bloque.id_proceso, bloque.tamano, proceso.cuanto_restante);
}

// Formato de proceso: [Id,tamano pedido,cuanto] 
void imprimirProceso(Simulador &simulador, int indice_proceso) {
    Proceso &proceso = simulador.procesos[indice_proceso];
    printf("[%d,%d,%d]", proceso.id, proceso.tamano_pedido, proceso.cuanto_restante);
}

// Imprime toda la memoria, bloque por bloque en una sola linea
void imprimirMemoria(Simulador &simulador, int buddy1, int buddy2) {

    bool esBuddy = simulador.configuracion.algoritmo == BUDDY_SYSTEM;

    // La memoria solo esta dividida si hay mas de un bloque.
    // Si es un solo bloque (libre u ocupado), no se imprimen I, @ ni D
    bool memoria_dividida = esBuddy &&
                            simulador.primer_split_hecho &&
                            simulador.memoria.size() > 1;

    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    GetConsoleScreenBufferInfo(consola, &info);
    WORD color_original = info.wAttributes;

    // Delimitador inicial solamente si la memoria esta dividida
    if (memoria_dividida)
        printf("I ");

    bool arroba_impresa = false;

    for (int i = 0; i < (int)simulador.memoria.size(); i++) {

        Bloque &bloque = simulador.memoria[i];

        // Imprimir el primer split
        if (memoria_dividida &&
            !arroba_impresa &&
            bloque.direccion == simulador.direccion_primer_split) {

            SetConsoleTextAttribute(consola, color_original);
            printf(" \033[45m @ \033[0m ");
            arroba_impresa = true;
        }

        // Resaltar los buddies que se van a fusionar
        if (esBuddy && (i == buddy1 || i == buddy2)) {
            SetConsoleTextAttribute(consola,
                FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        } else {
            SetConsoleTextAttribute(consola, color_original);
        }

        imprimirBloque(simulador, bloque, esBuddy && (i == buddy1 || i == buddy2));

        // Si la frontera del primer split quedo dentro de un bloque fusionado
        if (memoria_dividida &&
            !arroba_impresa &&
            bloque.direccion < simulador.direccion_primer_split &&
            bloque.direccion + bloque.tamano > simulador.direccion_primer_split) {

            SetConsoleTextAttribute(consola, color_original);
            printf(" \033[45m @ \033[0m ");
            arroba_impresa = true;
        }
    }

    SetConsoleTextAttribute(consola, color_original);

    // Delimitador final solamente si la memoria esta dividida
    if (memoria_dividida)
        printf(" D");

    printf("\n");
}

// Imprime la cola RR (del frente hacia el final), separada por espacios
void imprimirColaRoundRobin(Simulador &simulador) {
    for (int i = 0; i < (int)simulador.cola_round_robin.size(); i++) {
        if (i > 0) {
            printf(" ");
        }
        imprimirProceso(simulador, simulador.cola_round_robin[i]);
    }
    printf("\n");
}

// Estadisticas posteriores a la ejecucion
// Tiempo de atencion de un proceso = tiempo en que termino - tiempo en que fue generado.
void imprimirEstadisticas(Simulador &simulador) {
    double suma_atencion = 0;
    for (int i = 0; i < (int)simulador.procesos.size(); i++) {
        Proceso &proceso = simulador.procesos[i];
        if (proceso.tiempo_fin >= 0) {
            suma_atencion += proceso.tiempo_fin - proceso.tiempo_llegada;
        }
    }
    double tiempo_medio = 0;
    if (simulador.procesos_atendidos > 0) {
        tiempo_medio = suma_atencion / simulador.procesos_atendidos;
    }
    printf("\nTiempo medio de atencion a procesos: %.2f", tiempo_medio);
    cout << " unidades de tiempo " << endl;
    printf("Numero total de procesos atendidos: %d\n", simulador.procesos_atendidos);
}

//cuando el proceso arranca tu decides

// para revisar el teclado al instante 
void esperarSiguienteCiclo(Simulador &simulador) {
    fflush(stdout);// forzar a que todo lo impreso salga a pantalla antes de esperar
    int esperado = 0;
    while (esperado < simulador.configuracion.retardo_ms && !simulador.salir) {
        Sleep(50);
        esperado += 50;
        revisarTeclado(simulador);
    }
}

// Procesa las teclas de control sin bloquear el programa 
void revisarTeclado(Simulador &simulador) {
    while (_kbhit()) {
        int tecla = _getch();
        if (tecla == 0 || tecla == 224) {
            _getch();
            continue;
        }
        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            simulador.salir = true;// condicion de paro
        } else if (tecla == '+') {
            // Mas rapido:  con minimo de 50 ms
            simulador.configuracion.retardo_ms = simulador.configuracion.retardo_ms / 2 < 50 ? 50 : simulador.configuracion.retardo_ms / 2;
        } else if (tecla == '-') {
            // Mas lento, con tope de 5000 ms
            simulador.configuracion.retardo_ms = simulador.configuracion.retardo_ms * 2 > 5000 ? 5000 : simulador.configuracion.retardo_ms * 2;
        }
    }
}