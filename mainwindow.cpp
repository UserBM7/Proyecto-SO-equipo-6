#include "mainwindow.h"
#include "ui_mainwindow.h"
//LLIBRERIAS para
//cuadros de alerta numeros aleatorios y botones y acomodar los cuadros dentro de los scroll
#include <QIntValidator>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QScrollBar>
#include <QProgressBar>
#include <QTimer>
#include <QFontMetrics>
#include <QRandomGenerator>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    srand(static_cast<unsigned int>(time(nullptr)));
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::ejecutarCiclo);

    // Valores iniciales por defecto cargados tambien en las cajitas
    sim.configuracion.algoritmo = PEOR_AJUSTE;
    sim.configuracion.memoria_total_kb = 1024;
    sim.configuracion.cuanto_sistema = 3;
    sim.configuracion.tamano_maximo_proceso = 512;
    sim.configuracion.cuanto_maximo_proceso = 10;
    sim.configuracion.retardo_ms = 800;

    ui->txtquantumsis->setText("3");
    ui->txtmemoriapr->setText("512");
    ui->txtquantumpr->setText("10");

    // Validadores: solo numeros positivos y tope dinamico en memoria de proceso
    QIntValidator *validador_general = new QIntValidator(1, 9999999, this);
    QIntValidator *validador_mem_pr = new QIntValidator(1, sim.configuracion.memoria_total_kb, this);
    ui->txtquantumsis->setValidator(validador_general);
    ui->txtmemoriapr->setValidator(validador_mem_pr);
    ui->txtquantumpr->setValidator(validador_general);

    // Autoajustar tamanio de letra y evitar que escriban mas memoria que la total
    connect(ui->txtquantumsis, &QLineEdit::textChanged, this, [this]() { ajustar_Tamanio_texto(ui->txtquantumsis); });
    connect(ui->txtquantumpr,  &QLineEdit::textChanged, this, [this]() { ajustar_Tamanio_texto(ui->txtquantumpr); });
    connect(ui->txtmemoriapr,  &QLineEdit::textChanged, this, [this]() {
        if (ui->txtmemoriapr->text().toInt() > sim.configuracion.memoria_total_kb) {
            ui->txtmemoriapr->setText(QString::number(sim.configuracion.memoria_total_kb));
        }
        ajustar_Tamanio_texto(ui->txtmemoriapr);
    });

    // Botones de Algoritmo (actualizan al instante antes de correr)
    connect(ui->btnpeor, &QPushButton::clicked, this, [this]() {
        sim.configuracion.algoritmo = PEOR_AJUSTE;
        resaltar_Botones_Activos();
        inicializarSimulador();
        actualizar_Interfaz();
    });
    connect(ui->btnbuddy, &QPushButton::clicked, this, [this]() {
        sim.configuracion.algoritmo = BUDDY_SYSTEM;
        resaltar_Botones_Activos();
        inicializarSimulador();
        actualizar_Interfaz();
    });

    // Botones de Memoria del Sistema (1 MB, 4 MB, 8 MB) con actualizacion inmediata
    auto cambiarMemoriaTotal = [this, validador_mem_pr](int nueva_mem) {
        sim.configuracion.memoria_total_kb = nueva_mem;
        validador_mem_pr->setTop(nueva_mem);
        if (ui->txtmemoriapr->text().toInt() > nueva_mem) {
            ui->txtmemoriapr->setText(QString::number(nueva_mem));
        }
        resaltar_Botones_Activos();
        inicializarSimulador();
        actualizar_Interfaz();
    };
    connect(ui->btnunmega,     &QPushButton::clicked, this, [=]() { cambiarMemoriaTotal(1024); });
    connect(ui->btncuatromega, &QPushButton::clicked, this, [=]() { cambiarMemoriaTotal(4096); });
    connect(ui->btnochomegas,  &QPushButton::clicked, this, [=]() { cambiarMemoriaTotal(8192); });

    // Botones + y - de Quantum del sistema
    connect(ui->btnmasquantum, &QPushButton::clicked, this, [this]() {
        ui->txtquantumsis->setText(QString::number(ui->txtquantumsis->text().toInt() + 1));
    });
    connect(ui->btnmenosquantum, &QPushButton::clicked, this, [this]() {
        ui->txtquantumsis->setText(QString::number(std::max(1, ui->txtquantumsis->text().toInt() - 1)));
    });

    // Botones + y - de Memoria max. de proceso (topado a la memoria total)
    connect(ui->btnmasmemoria, &QPushButton::clicked, this, [this]() {
        int val = std::min(sim.configuracion.memoria_total_kb, ui->txtmemoriapr->text().toInt() + 32);
        ui->txtmemoriapr->setText(QString::number(val));
    });
    connect(ui->btnmenosmemoria, &QPushButton::clicked, this, [this]() {
        ui->txtmemoriapr->setText(QString::number(std::max(1, ui->txtmemoriapr->text().toInt() - 32)));
    });

    // Botones + y - de Quantums max. de proceso
    connect(ui->btnmascuantumspr, &QPushButton::clicked, this, [this]() {
        ui->txtquantumpr->setText(QString::number(ui->txtquantumpr->text().toInt() + 1));
    });
    connect(ui->btnmenoscuantumspr, &QPushButton::clicked, this, [this]() {
        ui->txtquantumpr->setText(QString::number(std::max(1, ui->txtquantumpr->text().toInt() - 1)));
    });

    // Botones de Velocidad (siempre activos incluso durante la simulacion)
    connect(ui->btnlento,  &QPushButton::clicked, this, [this]() { sim.configuracion.retardo_ms = 1400; if (timer->isActive()) timer->setInterval(1400); });
    connect(ui->btnnormal, &QPushButton::clicked, this, [this]() { sim.configuracion.retardo_ms = 750;  if (timer->isActive()) timer->setInterval(750); });
    connect(ui->btnveloz,  &QPushButton::clicked, this, [this]() { sim.configuracion.retardo_ms = 250;  if (timer->isActive()) timer->setInterval(250); });
    connect(ui->btnmasvel, &QPushButton::clicked, this, [this]() {
        sim.configuracion.retardo_ms = std::max(100, sim.configuracion.retardo_ms - 150);
        if (timer->isActive()) timer->setInterval(sim.configuracion.retardo_ms);
    });
    connect(ui->btnmenosvel, &QPushButton::clicked, this, [this]() {
        sim.configuracion.retardo_ms = std::min(3000, sim.configuracion.retardo_ms + 150);
        if (timer->isActive()) timer->setInterval(sim.configuracion.retardo_ms);
    });

    // Botones principales de control
    connect(ui->btncorrer, &QPushButton::clicked, this, [this]() {
        if (sim.ciclo_actual == 0) {
            // No arrancar con campos vacios o en 0 (antes se cambiaban a 1 sin avisar)
            QStringList invalidos;
            if (ui->txtquantumsis->text().toInt() < 1) invalidos << "Quantum de sistema";
            if (ui->txtmemoriapr->text().toInt() < 1)  invalidos << "Memoria max. de proceso";
            if (ui->txtquantumpr->text().toInt() < 1)  invalidos << "Quantums max. de proceso";
            if (!invalidos.isEmpty()) {
                QMessageBox::warning(this, "Datos incompletos",
                                     "Escribe un numero entero mayor o igual a 1 en:\n\n- " + invalidos.join("\n- "));
                return;
            }
            inicializarSimulador();
        }
        establecerControlesBloqueados(true);
        sim.salir = false;
        timer->start(sim.configuracion.retardo_ms);
    });

    connect(ui->btnpausa, &QPushButton::clicked, this, [this]() {
        timer->stop();
    });
    connect(ui->btnreiniciar, &QPushButton::clicked, this, [this]() {
        timer->stop();
        establecerControlesBloqueados(false); // Desbloquea configuracion al reiniciar
        inicializarSimulador();
        actualizar_Interfaz();
    });
    connect(ui->btnsalir, &QPushButton::clicked, this, [this]() {
        timer->stop();
        sim.salir = true;
        long long suma_tiempos = 0;
        for (const auto &p : sim.procesos) {
            if (p.tiempo_fin != -1) suma_tiempos += (p.tiempo_fin - p.tiempo_llegada);
        }
        double promedio = (sim.procesos_atendidos > 0) ? (double)suma_tiempos / sim.procesos_atendidos : 0.0;
        QMessageBox::information(this, "Simulación Detenida - Resumen Final",
                                 QString("Procesos atendidos (descargados): %1\nTiempo medio de atención: %2 unidades de tiempo")
                                     .arg(sim.procesos_atendidos)
                                     .arg(promedio, 0, 'f', 2));
        close();
    });


    resaltar_Botones_Activos();
    inicializarSimulador();
    actualizar_Interfaz();
    mostrar_Pantalla_carga();


}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::inicializarSimulador()
{
    sim.configuracion.cuanto_sistema = std::max(1, ui->txtquantumsis->text().toInt());
    sim.configuracion.tamano_maximo_proceso = std::max(1, ui->txtmemoriapr->text().toInt());
    sim.configuracion.cuanto_maximo_proceso = std::max(1, ui->txtquantumpr->text().toInt());

    sim.memoria.clear();
    sim.procesos.clear();
    sim.cola_round_robin.clear();

    Bloque inicial;
    inicial.direccion = 0;
    inicial.tamano = sim.configuracion.memoria_total_kb;
    inicial.id_proceso = 0;
    sim.memoria.push_back(inicial);

    sim.indice_en_espera = -1;
    sim.reloj = 0;
    sim.ciclo_actual = 0;
    sim.procesos_atendidos = 0;
    sim.salir = false;
    sim.primer_split_hecho = false;
    sim.direccion_primer_split = -1;
    indice_ejecutando_actual = -1;
    indice_mostrar_pendiente = -1;

    // Estado de los pasos visuales: si se reinicia a mitad de un ciclo no debe quedar nada pendiente
    subpaso_visual = 0;
    ultimo_id_descargado = -1;
    direccion_ultimo_descargado = -1;
    proceso_esta_pendiente = false;
    hubo_ejecucion = false;
    entro_tras_espera = false;
    union_previsualizada = false;
    rangos_union.clear();
}

int MainWindow::siguientePotenciaDeDos(int tamano)
{
    int potencia = TAMANO_MINIMO_BUDDY;
    while (potencia < tamano) potencia *= 2;
    return potencia;
}

int MainWindow::generarProceso()
{
    Proceso p;
    p.id = static_cast<int>(sim.procesos.size()) + 1;
    p.tamano_pedido = 1 + (rand() % sim.configuracion.tamano_maximo_proceso);
    p.cuanto_restante = 1 + (rand() % sim.configuracion.cuanto_maximo_proceso);
    p.cuanto_inicial = p.cuanto_restante;
    p.tiempo_llegada = sim.reloj;
    p.tiempo_fin = -1;
    p.color = colorAleatorioProceso(); // color al azar (no altera los numeros de rand() de la simulacion)

    sim.procesos.push_back(p);
    return static_cast<int>(sim.procesos.size()) - 1;
}

bool MainWindow::asignarPeorAjuste(Proceso &proceso)
{
    int mejor_indice = -1;
    int mayor_tamano = -1;

    for (int i = 0; i < static_cast<int>(sim.memoria.size()); i++) {
        if (sim.memoria[i].id_proceso == 0 && sim.memoria[i].tamano >= proceso.tamano_pedido) {
            if (sim.memoria[i].tamano > mayor_tamano) {
                mayor_tamano = sim.memoria[i].tamano;
                mejor_indice = i;
            }
        }
    }
    if (mejor_indice == -1) return false;

    int sobrante = sim.memoria[mejor_indice].tamano - proceso.tamano_pedido;
    int dir_base = sim.memoria[mejor_indice].direccion;

    sim.memoria[mejor_indice].tamano = proceso.tamano_pedido;
    sim.memoria[mejor_indice].id_proceso = proceso.id;

    if (sobrante > 0) {
        Bloque hueco;
        hueco.direccion = dir_base + proceso.tamano_pedido;
        hueco.tamano = sobrante;
        hueco.id_proceso = 0;
        sim.memoria.insert(sim.memoria.begin() + mejor_indice + 1, hueco);
    }
    return true;
}

bool MainWindow::asignarBuddy(Proceso &proceso)
{
    int necesario = siguientePotenciaDeDos(proceso.tamano_pedido);
    if (necesario > sim.configuracion.memoria_total_kb) return false;

    while (true) {
        int mejor_indice = -1;
        int menor_tamano = sim.configuracion.memoria_total_kb + 1;

        for (int i = 0; i < static_cast<int>(sim.memoria.size()); i++) {
            if (sim.memoria[i].id_proceso == 0 && sim.memoria[i].tamano >= necesario) {
                if (sim.memoria[i].tamano < menor_tamano) {
                    menor_tamano = sim.memoria[i].tamano;
                    mejor_indice = i;
                }
            }
        }
        if (mejor_indice == -1) return false;

        if (sim.memoria[mejor_indice].tamano == necesario) {
            sim.memoria[mejor_indice].id_proceso = proceso.id;
            return true;
        }

        int mitad = sim.memoria[mejor_indice].tamano / 2;
        if (!sim.primer_split_hecho) {
            sim.primer_split_hecho = true;
            sim.direccion_primer_split = sim.memoria[mejor_indice].direccion + mitad;
        }
        sim.memoria[mejor_indice].tamano = mitad;

        Bloque hermano;
        hermano.direccion = sim.memoria[mejor_indice].direccion + mitad;
        hermano.tamano = mitad;
        hermano.id_proceso = 0;
        sim.memoria.insert(sim.memoria.begin() + mejor_indice + 1, hermano);
    }
}

bool MainWindow::colocarEnMemoria(int indice_proceso)
{
    bool entro = (sim.configuracion.algoritmo == PEOR_AJUSTE)
    ? asignarPeorAjuste(sim.procesos[indice_proceso])
    : asignarBuddy(sim.procesos[indice_proceso]);

    if (entro) sim.cola_round_robin.push_back(indice_proceso);
    return entro;
}

bool MainWindow::condensarHuecos()
{
    bool cambio = false;
    for (int i = 0; i + 1 < static_cast<int>(sim.memoria.size()); ) {
        if (sim.memoria[i].id_proceso == 0 && sim.memoria[i + 1].id_proceso == 0) {
            sim.memoria[i].tamano += sim.memoria[i + 1].tamano;
            sim.memoria.erase(sim.memoria.begin() + i + 1);
            cambio = true;
        } else {
            i++;
        }
    }
    return cambio;
}

bool MainWindow::fusionarBuddies(int pos)
{
    bool cambio = false;
    while (pos >= 0 && pos < static_cast<int>(sim.memoria.size())) {
        if (sim.memoria[pos].id_proceso != 0) break;
        int tam = sim.memoria[pos].tamano;
        int dir = sim.memoria[pos].direccion;
        int dir_buddy = dir ^ tam;

        if (dir_buddy > dir && pos + 1 < static_cast<int>(sim.memoria.size())) {
            if (sim.memoria[pos + 1].id_proceso == 0 && sim.memoria[pos + 1].direccion == dir_buddy && sim.memoria[pos + 1].tamano == tam) {
                sim.memoria[pos].tamano = tam * 2;
                sim.memoria.erase(sim.memoria.begin() + pos + 1);
                cambio = true;
                continue;
            }
        } else if (dir_buddy < dir && pos - 1 >= 0) {
            if (sim.memoria[pos - 1].id_proceso == 0 && sim.memoria[pos - 1].direccion == dir_buddy && sim.memoria[pos - 1].tamano == tam) {
                sim.memoria[pos - 1].tamano = tam * 2;
                sim.memoria.erase(sim.memoria.begin() + pos);
                pos--;
                cambio = true;
                continue;
            }
        }
        break;
    }
    return cambio;
}

int MainWindow::liberarMemoria(int id_proceso)
{
    int pos = -1;
    for (int i = 0; i < static_cast<int>(sim.memoria.size()); i++) {
        if (sim.memoria[i].id_proceso == id_proceso) {
            sim.memoria[i].id_proceso = 0;
            pos = i;
            break;
        }
    }
    if (pos == -1) return -1;

    if (sim.configuracion.algoritmo == PEOR_AJUSTE) condensarHuecos();
    else fusionarBuddies(pos);
    return pos;
}

// FASE 3 (Ejecucion): el primero de la cola Round Robin pasa al CPU y usa min(quantum, lo que le falta).
// Devuelve false si no habia nadie en la cola (fase omitida).
bool MainWindow::ejecutarEnCPU()
{
    if (sim.cola_round_robin.empty()) {
        indice_ejecutando_actual = -1;
        return false;
    }
    int idx = sim.cola_round_robin.front();
    sim.cola_round_robin.pop_front();
    indice_ejecutando_actual = idx;

    int paso = std::min(sim.configuracion.cuanto_sistema, sim.procesos[idx].cuanto_restante);
    sim.procesos[idx].cuanto_restante -= paso;
    sim.reloj += paso;
    return true;
}

// FASE 4 (Liberacion): si el proceso que se ejecuto ya termino, su bloque se vuelve hueco
// (sin unir todavia); si aun le faltan quantums, se forma de nuevo al FINAL de la cola.
// Devuelve false si en este ciclo no se ejecuto nadie (fase omitida).
bool MainWindow::liberarOReencolar()
{
    if (!hubo_ejecucion || indice_ejecutando_actual == -1) return false;
    int idx = indice_ejecutando_actual;

    if (sim.procesos[idx].cuanto_restante == 0) {
        sim.procesos[idx].tiempo_fin = sim.reloj;
        sim.procesos_atendidos++;
        ultimo_id_descargado = sim.procesos[idx].id;
        for (auto &b : sim.memoria) {
            if (b.id_proceso == ultimo_id_descargado) {
                b.id_proceso = 0;
                direccion_ultimo_descargado = b.direccion;
                break;
            }
        }
    } else {
        sim.cola_round_robin.push_back(idx);
    }
    return true;
}

// Peor ajuste une huecos vecinos; Buddy System fusiona buddies libres. Devuelve true si unio algo.
bool MainWindow::aplicarUnion()
{
    if (sim.configuracion.algoritmo == PEOR_AJUSTE) {
        return condensarHuecos();
    }
    bool hubo_union = false;
    for (int i = 0; i < static_cast<int>(sim.memoria.size()); i++) {
        if (sim.memoria[i].id_proceso == 0) {
            if (fusionarBuddies(i)) { hubo_union = true; i = -1; }
        }
    }
    return hubo_union;
}

// FASE 5 (Condensacion) en dos pasos visuales:
//   1) se marcan en azul TODOS los bloques que se van a juntar (todavia separados)
//   2) se juntan y el bloque resultante queda marcado en azul
// Devuelve 0 si no hay nada que unir (fase omitida), 1 tras el paso 1 y 2 tras el paso 2.
int MainWindow::condensarMemoria()
{
    if (!union_previsualizada) {
        rangos_union.clear();
        if (ultimo_id_descargado == -1) return 0;

        // Se prueba la union sobre la memoria y se regresa al estado anterior, solo para saber que se va a juntar
        std::vector<Bloque> antes = sim.memoria;
        bool hubo_union = aplicarUnion();
        std::vector<Bloque> despues = sim.memoria;
        sim.memoria = antes;

        if (!hubo_union) {
            ultimo_id_descargado = -1;
            return 0;
        }
        // Bloques libres que no existian antes = bloques que salen de juntar varios
        for (const Bloque &d : despues) {
            if (d.id_proceso != 0) continue;
            bool ya_existia = false;
            for (const Bloque &a : antes) {
                if (a.id_proceso == 0 && a.direccion == d.direccion && a.tamano == d.tamano) ya_existia = true;
            }
            if (!ya_existia) rangos_union.push_back({d.direccion, d.tamano});
        }
        union_previsualizada = true;
        return 1;
    }

    aplicarUnion();
    union_previsualizada = false;
    ultimo_id_descargado = -1;
    return 2;
}

// true si el bloque es un hueco que forma parte de una union (antes o despues de juntarse)
bool MainWindow::bloqueEnUnion(const Bloque &b) const
{
    if (b.id_proceso != 0) return false;
    for (const auto &r : rangos_union) {
        if (b.direccion >= r.first && b.direccion + b.tamano <= r.first + r.second) return true;
    }
    return false;
}

// Cada tick del timer ejecuta UNA fase del ciclo:
//   0 Crear proceso -> 1 Colocacion -> 2 Ejecucion -> 3 Liberacion -> 4 Condensacion
// Una fase que SI se hace se marca con borde azul y dura el tiempo normal del paso.
// Una fase que se OMITE se marca con letra roja y dura solo un instante.
void MainWindow::ejecutarCiclo()
{
    const int fase = subpaso_visual;
    bool omitida = false;
    bool avanzar = true; // la Condensacion se queda un paso extra para mostrar los bloques antes de unirlos

    switch (fase) {
    case 0: // CREAR PROCESO
        sim.ciclo_actual++;
        hubo_ejecucion = false;
        entro_tras_espera = false;
        rangos_union.clear();
        indice_ejecutando_actual = -1; // nuevo ciclo: todavia nadie esta en el CPU
        if (sim.indice_en_espera == -1) {
            sim.indice_en_espera = generarProceso();
            proceso_esta_pendiente = false;
        } else {
            omitida = true; // no se crea otro: el pendiente sigue esperando entrar
        }
        indice_mostrar_pendiente = sim.indice_en_espera;
        break;

    case 1: // COLOCACION (memoria + cola de Round Robin)
        if (colocarEnMemoria(sim.indice_en_espera)) {
            sim.indice_en_espera = -1;
            entro_tras_espera = proceso_esta_pendiente; // estaba pendiente y por fin entro -> verde
            proceso_esta_pendiente = false;
        } else {
            proceso_esta_pendiente = true;
            omitida = true; // no cupo
        }
        break;

    case 2: // EJECUCION
        hubo_ejecucion = ejecutarEnCPU();
        omitida = !hubo_ejecucion;
        break;

    case 3: // LIBERACION (o regreso al final de la cola)
        omitida = !liberarOReencolar();
        break;

    case 4: // CONDENSACION / FUSION
        indice_ejecutando_actual = -1; // el CPU ya quedo vacio: solo se ocupa en Ejecucion y Liberar/encolar
        {
            int resultado = condensarMemoria();
            omitida = (resultado == 0);
            avanzar = (resultado != 1); // tras mostrar los bloques a unir, el siguiente tick los une
        }
        break;
    }

    subpaso_visual = avanzar ? (fase + 1) % 5 : fase;
    actualizar_Interfaz();

    // La fase omitida solo se ve un instante; la que se hace dura el paso completo
    if (timer->isActive()) {
        timer->setInterval(omitida ? std::max(150, sim.configuracion.retardo_ms / 3)
                                   : sim.configuracion.retardo_ms);
    }
}



void MainWindow::ajustar_Tamanio_texto(QLineEdit *campo)
{
    int largo = campo->text().length();
    int tam_fuente = 28;
    if (largo >= 7) tam_fuente = 14;
    else if (largo >= 5) tam_fuente = 18;
    else if (largo >= 4) tam_fuente = 22;

    campo->setStyleSheet(QString(
                             "background-color: transparent; border: none; color: white; "
                             "font-size: %1px; font-weight: bold; qproperty-alignment: AlignCenter;"
                             ).arg(tam_fuente));
}

void MainWindow::dibujar_ColaRR()
{
    int pos_scroll = ui->scrollCola->verticalScrollBar()->value();
    QWidget *contenedor = new QWidget();
    contenedor->setStyleSheet("background: transparent;");
    QVBoxLayout *layout = new QVBoxLayout(contenedor);
    layout->setSpacing(6);
    layout->setContentsMargins(6, 6, 6, 6);

    // Recorrer la cola de Round Robin y crear un cuadro de altura fija por proceso
    for (int idx : sim.cola_round_robin) {
        const Proceso &p = sim.procesos[idx];
        QFrame *tarjeta = new QFrame();
        tarjeta->setFixedHeight(44);
        tarjeta->setStyleSheet(QString(
                                   "background-color: %1; border-radius: 6px; border: 1px solid rgba(255,255,255,80);"
                                   ).arg(p.color.name()));

        QHBoxLayout *fila = new QHBoxLayout(tarjeta);
        QLabel *texto = new QLabel(QString("[%1, %2 KB, %3 q]")
                                       .arg(p.id).arg(p.tamano_pedido).arg(p.cuanto_restante));
        texto->setAlignment(Qt::AlignCenter);
        texto->setStyleSheet("color: white; font-size: 18px; font-weight: bold; background: transparent; border: none;"); // antes 15px
        fila->addWidget(texto);

        layout->addWidget(tarjeta);
    }

    layout->addStretch();
    ui->scrollCola->setWidget(contenedor);
    ui->scrollCola->verticalScrollBar()->setValue(pos_scroll);
}

void MainWindow::dibujar_Memoria()
{
    int pos_scroll = ui->scrollMmemoria->verticalScrollBar()->value();

    QWidget *contenedor = new QWidget();
    contenedor->setStyleSheet("background: transparent;");
    QVBoxLayout *layout = new QVBoxLayout(contenedor);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 6, 6, 6);

    // ESCALA FIJA (no cambia durante la simulacion porque depende solo de la configuracion):
    //  - El proceso mas grande posible (tamano maximo de proceso) mide LA MITAD del panel,
    //    es decir, un panel completo = 2 x tamano maximo de proceso (en KB).
    //  - Tope: toda la memoria mide como maximo 16 paneles de scroll (un panel >= memoria / 16).
    //  - Si la memoria entera cabe en un panel, ocupa el panel completo.
    //  - Ningun bloque mide menos de ALTO_MINIMO px para que su texto se lea.
    QWidget *vista = ui->scrollMmemoria->viewport();
    const int margen = 6;
    const int ALTO_MINIMO = 26;
    const int total_kb = sim.configuracion.memoria_total_kb;
    const int alto_panel = std::max(1, vista->height() - 2 * margen);

    double kb_por_panel = std::max(2.0 * sim.configuracion.tamano_maximo_proceso, total_kb / 16.0);
    kb_por_panel = std::min(kb_por_panel, static_cast<double>(total_kb));
    const double px_por_kb = alto_panel / kb_por_panel;
    const bool habra_scroll = kb_por_panel < total_kb;
    const int ancho_texto = vista->width() - 2 * margen - 8 - 6
                            - (habra_scroll ? ui->scrollMmemoria->verticalScrollBar()->sizeHint().width() : 0);

    for (const Bloque &b : sim.memoria) {
        QFrame *bloque_ui = new QFrame();
        int alto = std::max(ALTO_MINIMO, static_cast<int>(std::llround(b.tamano * px_por_kb)));
        bloque_ui->setFixedHeight(alto);

        QString color_fondo = "#2C2F36"; // Gris oscuro para los huecos libres
        QString estilo_borde = "1px solid rgba(255,255,255,90)";
        int cuanto_mostrar = 0;
        QString estado_extra = "";

        if (b.id_proceso != 0) {
            const Proceso &p = sim.procesos[b.id_proceso - 1];
            color_fondo = p.color.name();
            cuanto_mostrar = p.cuanto_restante;
        } else if (ultimo_id_descargado != -1 && b.direccion == direccion_ultimo_descargado) {
            estilo_borde = "4px solid #00E5FF"; // Mismo borde azul neon
            estado_extra = "  [LIBERANDO]";
        }
        // Condensacion / fusion: el bloque que se libero se queda en AZUL; los huecos vecinos que se le
        // van a juntar y el bloque que resulta de la union van en AMARILLO
        const bool es_el_liberado = (ultimo_id_descargado != -1 && b.direccion == direccion_ultimo_descargado);
        if (bloqueEnUnion(b) && !es_el_liberado) {
            estilo_borde = "4px solid #FFD600";
        }


        bloque_ui->setStyleSheet(QString("background-color: %1; border-radius: 6px; border: %2;").arg(color_fondo, estilo_borde));

        QHBoxLayout *fila = new QHBoxLayout(bloque_ui);
        fila->setContentsMargins(4, 0, 4, 0); // sin margen vertical: el texto ya no se corta en bloques chicos
        QString etiqueta = QString("[%1, %2 KB, %3]%4").arg(b.id_proceso).arg(b.tamano).arg(cuanto_mostrar).arg(estado_extra);

        // Marca @ del primer split en Buddy System (como en tu codigo original)
        if (sim.configuracion.algoritmo == BUDDY_SYSTEM && sim.primer_split_hecho && b.direccion == sim.direccion_primer_split) {
            etiqueta += "  @";
        }

        QLabel *texto = new QLabel(etiqueta);
        texto->setAlignment(Qt::AlignCenter);
        // Letra de 15 px como antes; solo se reduce si el texto no cabe en el ancho o el alto del bloque
        QFont fuente = texto->font();
        fuente.setBold(true);
        int px = std::max(9, std::min(15, alto - 8));
        for (; px > 9; px--) {
            fuente.setPixelSize(px);
            if (QFontMetrics(fuente).horizontalAdvance(etiqueta) <= ancho_texto) break;
        }
        texto->setStyleSheet(QString("color: white; font-size: %1px; font-weight: bold; background: transparent; border: none;").arg(px));
        // En bloques mas altos que el panel (ej. el hueco enorme), la etiqueta va arriba para que se vea
        // en cuanto empieza el bloque; centrada quedaria perdida a la mitad del scroll.
        if (alto > vista->height()) {
            texto->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
            fila->setContentsMargins(4, 8, 4, 0);
        }
        fila->addWidget(texto);

        layout->addWidget(bloque_ui);
    }

    layout->addStretch();
    ui->scrollMmemoria->setWidget(contenedor);
    ui->scrollMmemoria->verticalScrollBar()->setValue(pos_scroll);
}

void MainWindow::actualizar_Interfaz()
{
    ui->lblCiclo->setText(QString::number(sim.ciclo_actual));



    // Tarjeta de Proceso Nuevo / Pendiente (borde rojo neón si está pendiente)
    if (indice_mostrar_pendiente != -1) {
        const Proceso &p = sim.procesos[indice_mostrar_pendiente];
        if (proceso_esta_pendiente) {
            ui->framePendiente->setStyleSheet(QString("#framePendiente { background-color: %1; border: 5px solid #FF1744; border-radius: 10px; }").arg(p.color.name()));
            ui->lblPendTextoFijoq->setText("PENDIENTE\nQuantums:");
        } else if (entro_tras_espera) {
            // Estaba pendiente y por fin entro a memoria: borde verde neon
            ui->framePendiente->setStyleSheet(QString("#framePendiente { background-color: %1; border: 5px solid #00E676; border-radius: 10px; }").arg(p.color.name()));
            ui->lblPendTextoFijoq->setText("ENTRÓ\nQuantums:");
        } else {
            ui->framePendiente->setStyleSheet(QString("#framePendiente { background-color: %1; border: none; border-radius: 10px; }").arg(p.color.name()));
            ui->lblPendTextoFijoq->setText("Total de\nQuantums:");
        }
        ui->lblproceso->setText(QString("P%1").arg(p.id));
        ui->lblTamaoProceso->setText(QString("%1 KB").arg(p.tamano_pedido));
        ui->TotaldeQuantums->setText(QString::number(p.cuanto_inicial));
    } else {
        ui->framePendiente->setStyleSheet("#framePendiente { background-color: rgba(40, 44, 52, 160); border: none; border-radius: 10px; }");
        ui->lblPendTextoFijoq->setText("Total de\nQuantums:");
        ui->lblproceso->setText("--");
        ui->lblTamaoProceso->setText("0 KB");
        ui->TotaldeQuantums->setText("0");
    }

    // Tarjeta de Proceso en Ejecución (borde azul neón cuando termina y se descarga)
    if (indice_ejecutando_actual != -1) {
        const Proceso &p = sim.procesos[indice_ejecutando_actual];
        // "-descargando-" solo durante la fase Liberar (subpaso_visual == 4 = la fase que acaba de mostrarse fue Liberar)
        if (p.cuanto_restante == 0 && subpaso_visual == 4 && ultimo_id_descargado == p.id) {
            ui->frameEjecucion->setStyleSheet(QString("#frameEjecucion { background-color: %1; border: 5px solid #00E5FF; border-radius: 10px; }").arg(p.color.name()));
            ui->lblprocesoej->setText(QString("P%1 -descargando-").arg(p.id));
        } else {
            ui->frameEjecucion->setStyleSheet(QString("#frameEjecucion { background-color: %1; border: none; border-radius: 9px; }").arg(p.color.name()));
            ui->lblprocesoej->setText(QString("P%1").arg(p.id));
        }
        ui->lbltamanioej->setText(QString("%1 KB").arg(p.tamano_pedido));
        ui->lblquantumej->setText(QString::number(p.cuanto_restante));
    } else {
        ui->frameEjecucion->setStyleSheet("#frameEjecucion { background-color: rgba(40, 44, 52, 160); border: none; border-radius: 10px; }");
        ui->lblprocesoej->setText("--");
        ui->lbltamanioej->setText("0 KB");
        ui->lblquantumej->setText("0");
    }

    // Calculo de estadisticas de memoria
    int mem_usada = 0, mem_libre = 0, huecos = 0, hueco_max = 0;
    for (const Bloque &b : sim.memoria) {
        if (b.id_proceso == 0) {
            mem_libre += b.tamano;
            huecos++;
            if (b.tamano > hueco_max) hueco_max = b.tamano;
        } else {
            mem_usada += b.tamano;
        }
    }
    // Porcentaje con 1 decimal (antes era division entera: 5 KB de 1024 salia "0 %")
    double porcentaje = (sim.configuracion.memoria_total_kb > 0)
                            ? (mem_usada * 100.0) / sim.configuracion.memoria_total_kb : 0.0;

    long long suma_tiempos = 0;
    for (const auto &p : sim.procesos) {
        if (p.tiempo_fin != -1) suma_tiempos += (p.tiempo_fin - p.tiempo_llegada);
    }
    double promedio = (sim.procesos_atendidos > 0) ? (double)suma_tiempos / sim.procesos_atendidos : 0.0;

    ui->label->setText(QString("%1 KB").arg(sim.configuracion.memoria_total_kb));
    ui->lblusoporcentaje->setText(QString("%1 %").arg(qRound(porcentaje))); // entero redondeado
    ui->labelmemorialibre->setText(QString("%1 KB").arg(mem_libre));
    ui->lblhuecos->setText(QString::number(huecos));
    ui->labelhuecosgrandes->setText(QString("%1 KB").arg(hueco_max));
    ui->lblpratendidos->setText(QString::number(sim.procesos_atendidos));
    // 2 decimales, igual que la version de terminal y que el resumen final al SALIR
    ui->lbltiempoatencion->setText(QString("%1 q").arg(promedio, 0, 'f', 2));
    {
        // Letra de 40 px como en el diseno; si el numero crece y ya no cabe, se va haciendo mas chica
        const QString texto_tiempo = ui->lbltiempoatencion->text();
        const int ancho_disponible = ui->lbltiempoatencion->width() - 6;
        QFont fuente = ui->lbltiempoatencion->font();
        fuente.setBold(true);
        int px = 40;
        for (; px > 12; px--) {
            fuente.setPixelSize(px);
            if (QFontMetrics(fuente).horizontalAdvance(texto_tiempo) <= ancho_disponible) break;
        }
        ui->lbltiempoatencion->setStyleSheet(
            QString("color: white; font-size: %1px; font-weight: bold; background: transparent;").arg(px));
    }
    ui->lblexistentes->setText(QString::number(sim.procesos.size()));

    dibujar_ColaRR();
    dibujar_Memoria();
}

void MainWindow::resaltar_Botones_Activos()
{
    QString activo = "border: 4px solid #FFD600; border-radius: 8px; background-color: rgba(0, 255, 0, 200);";
    QString normal = "border: none; background-color: transparent;";

    // Resaltar algoritmo seleccionado
    ui->btnpeor->setStyleSheet(ui->btnpeor->styleSheet() + (sim.configuracion.algoritmo == PEOR_AJUSTE ? activo : normal));
    ui->btnbuddy->setStyleSheet(ui->btnbuddy->styleSheet() + (sim.configuracion.algoritmo == BUDDY_SYSTEM ? activo : normal));

    // Resaltar memoria seleccionada
    ui->btnunmega->setStyleSheet(ui->btnunmega->styleSheet() + (sim.configuracion.memoria_total_kb == 1024 ? activo : normal));
    ui->btncuatromega->setStyleSheet(ui->btncuatromega->styleSheet() + (sim.configuracion.memoria_total_kb == 4096 ? activo : normal));
    ui->btnochomegas->setStyleSheet(ui->btnochomegas->styleSheet() + (sim.configuracion.memoria_total_kb == 8192 ? activo : normal));
}

void MainWindow::mostrar_Pantalla_carga()
{
    pantalla_carga = new QFrame(this);
    pantalla_carga->setGeometry(0, 0, this->width(), this->height());
    pantalla_carga->setStyleSheet("QFrame { border-image: url(\":/fondo de carga1.png\"); }");

    // Barra de progreso acomodada justo debajo de "Cargando . . ."
    QProgressBar *barra = new QProgressBar(pantalla_carga);
    barra->setFixedWidth(480);
    barra->setFixedHeight(22);
    barra->setRange(0, 100);
    barra->setValue(0);
    barra->setTextVisible(false);
    barra->move((this->width() - 480) / 2, (this->height() / 2) + 120);
    barra->setStyleSheet(
        "QProgressBar { background-color: rgba(0, 0, 0, 150); border: 2px solid #00E5FF; border-radius: 10px; border-image: none; }"
        "QProgressBar::chunk { background-color: #00E5FF; border-radius: 8px; }"
        );

    // My Melody animada (.gif) ubicada abajito de la barra de carga
    QLabel *lbl_monito = new QLabel(pantalla_carga);
    lbl_monito->setStyleSheet("background: transparent; border-image: none;");
    animacion_monito = new QMovie(":/monito2.gif", QByteArray(), this);
    animacion_monito->setScaledSize(QSize(175, 175));
    lbl_monito->setMovie(animacion_monito);
    lbl_monito->setFixedSize(175, 165);
    lbl_monito->move((this->width() - 175) / 2, (this->height() / 2) + 165);
    animacion_monito->start();

    pantalla_carga->show();
    pantalla_carga->raise();

    QTimer *reloj_carga = new QTimer(this);
    connect(reloj_carga, &QTimer::timeout, this, [this, barra, reloj_carga]() {
        int val = barra->value() + 1;
        barra->setValue(val);
        if (val >= 100) {
            reloj_carga->stop();
            animacion_monito->stop();
            pantalla_carga->deleteLater();
        }
    });
    reloj_carga->start(35);
}

void MainWindow::establecerControlesBloqueados(bool bloquear)
{
    bool activo = !bloquear;
    ui->btnpeor->setEnabled(activo);
    ui->btnbuddy->setEnabled(activo);
    ui->btnunmega->setEnabled(activo);
    ui->btncuatromega->setEnabled(activo);
    ui->btnochomegas->setEnabled(activo);
    ui->txtquantumsis->setEnabled(activo);
    ui->btnmasquantum->setEnabled(activo);
    ui->btnmenosquantum->setEnabled(activo);
    ui->txtmemoriapr->setEnabled(activo);
    ui->btnmasmemoria->setEnabled(activo);
    ui->btnmenosmemoria->setEnabled(activo);
    ui->txtquantumpr->setEnabled(activo);
    ui->btnmascuantumspr->setEnabled(activo);
    ui->btnmenoscuantumspr->setEnabled(activo);
}

// Color de cada proceso nuevo: se elige AL AZAR de la paleta, sin repetir ninguno de los
// ultimos 6 colores usados, para que procesos consecutivos se distingan bien.
// Usa QRandomGenerator (independiente de rand()), asi los tamanos y cuantos generados
// siguen siendo exactamente los mismos que en la version de terminal.
QColor MainWindow::colorAleatorioProceso()
{
    static const QString paleta[20] = {
        "#B71C1C", "#880E4F", "#4A148C", "#311B92", "#1A237E",
        "#0D47A1", "#01579B", "#006064", "#004D40", "#1B5E20",
        "#33691E", "#827717", "#F9A825", "#00ACC1", "#E65100",
        "#EC407A", "#3E2723", "#7CB342", "#AD1457", "#283593"
    };
    // Cambiados para que no se confundan: 3 naranjas casi iguales (#F57F17, #FF6F00, #BF360C)
    // -> amarillo #F9A825, turquesa #00ACC1, rosa #EC407A; y el gris #263238 (igual a los huecos)
    // -> verde lima #7CB342.
    static std::deque<int> recientes;
    int indice;
    do {
        indice = QRandomGenerator::global()->bounded(20);
    } while (std::find(recientes.begin(), recientes.end(), indice) != recientes.end());
    recientes.push_back(indice);
    if (recientes.size() > 6) recientes.pop_front();
    return QColor(paleta[indice]);
}
