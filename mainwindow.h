#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QColor>
#include <QMovie>
#include <QFrame>
#include <vector>
#include <deque>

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
    int cuanto_inicial;
    int tiempo_llegada;// valor del reloj cuando fue generado
    int tiempo_fin;// valor del reloj cuando termino (-1 = aun no termina)
    QColor color;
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
    std::vector<Bloque> memoria;// vector de tipo bloque llamado memoria
    std::vector<Proceso> procesos;// procesos[id - 1]
    std::deque<int> cola_round_robin;// guarda posiciones dentro de procesos
    int indice_en_espera;// -1 si nadie espera memoria
    int reloj;// tiempo simulado de CPU
    int ciclo_actual;
    int procesos_atendidos;// procesos
    bool salir;// true = el usuario presiono Q o ESC

    int direccion_primer_split;
    bool primer_split_hecho;
};

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:

    Ui::MainWindow *ui;

    Simulador sim;
    QTimer *timer;
    int indice_ejecutando_actual = -1;
    int indice_mostrar_pendiente = -1;
    bool proceso_esta_pendiente = false;
    int subpaso_visual = 0;
    int ultimo_id_descargado = -1;
    int direccion_ultimo_descargado = -1;
    bool hubo_ejecucion = false; // true si en la fase de Ejecucion de este ciclo un proceso uso el CPU
    void establecerControlesBloqueados(bool bloquear);


    void inicializarSimulador();
    void ejecutarCiclo();
    bool ejecutarEnCPU();
    bool liberarOReencolar();
    QColor colorAleatorioProceso();
    bool aplicarUnion();
    int condensarMemoria();
    bool bloqueEnUnion(const Bloque &b) const;
    bool entro_tras_espera = false;    // el pendiente por fin entro (tarjeta en verde)
    bool union_previsualizada = false; // Condensacion: ya se mostraron los bloques que se van a unir
    std::vector<std::pair<int, int>> rangos_union; // (direccion, tamano) de cada bloque que resulta de unir
    int generarProceso();
    bool colocarEnMemoria( int indice_proceso);
    bool asignarPeorAjuste( Proceso &proceso);
    bool asignarBuddy( Proceso &proceso);
    int siguientePotenciaDeDos(int tamano);
    int liberarMemoria( int id_proceso);
    bool condensarHuecos();
    bool fusionarBuddies( int posicion_bloque);
    void actualizar_Interfaz();
    void dibujar_ColaRR();
    void dibujar_Memoria();
    void ajustar_Tamanio_texto(class QLineEdit *campo);
    void resaltar_Botones_Activos();
    QFrame *pantalla_carga = nullptr;
    QMovie *animacion_monito = nullptr;
    void mostrar_Pantalla_carga();









};
#endif // MAINWINDOW_H
