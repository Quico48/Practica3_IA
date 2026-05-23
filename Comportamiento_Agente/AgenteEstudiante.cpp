#include "AgenteEstudiante.hpp"
#include <iostream>
#include <limits>
#include <vector>
#include <algorithm>
#include <cmath>
#include <functional>

// Función auxiliar para evaluar una ventana de N casillas
int evaluaVentana(const std::vector<int>& ventana, int miId, int rivalId) {
    int cuentaMias = 0, cuentaRival = 0, cuentaVacias = 0;
    for (int celda : ventana) {
        if (celda == miId) cuentaMias++;
        else if (celda == rivalId) cuentaRival++;
        else cuentaVacias++;
    }
    if (cuentaMias > 0 && cuentaRival > 0) return 0; // Ventana bloqueada
    if (cuentaMias == 5) return 1000000;
    if (cuentaRival == 5) return -1000000;
    if (cuentaMias == 4 && cuentaVacias == 1) return 12000;
    if (cuentaRival == 4 && cuentaVacias == 1) return -15000;
    if (cuentaMias == 3 && cuentaVacias == 2) return 1000;
    if (cuentaRival == 3 && cuentaVacias == 2) return -1200;
    if (cuentaMias == 2 && cuentaVacias == 3) return 100;
    if (cuentaRival == 2 && cuentaVacias == 3) return -120;
    return 0;
}

AgenteEstudiante::AgenteEstudiante(int id, int profundidadMax, double tiempoMax, int numHeuristica, ModoJuego modo) 
    : id(id), profundidadMax(profundidadMax), tiempoMaxSegundos(tiempoMax), numHeuristica(numHeuristica), modo(modo), abortarBanda(false) {
    nodosVisitados = 0;
}

bool AgenteEstudiante::tieneLimiteDeTiempo() const {
    return modo != ModoJuego::STATUS;
}

std::pair<int, int> AgenteEstudiante::think(const Tablero& tablero) {
    std::pair<int, int> mejor;
    nodosVisitados = 0;
    abortarBanda = false;
    inicioBusqueda = std::chrono::steady_clock::now();

    switch (modo)
    {
    case ModoJuego::ALEATORIO:
        return JuegaAleatorio(tablero);
        break;
    
    case ModoJuego::STATUS:
        Status(tablero, mejor);
        return mejor;
        break;    

    case ModoJuego::MINIMAX:
        minimax(tablero, 0, profundidadMax, mejor);
        return mejor;
        break; 

    case ModoJuego::INTELIGENTE:
        return JuegaInteligente(tablero);   
        break;
    }
        
    return {-1, -1};
}


/**
 * @brief Compara dos tableros para identificar cuál ha sido el movimiento realizado.
 * @param padre Estado inicial del tablero.
 * @param hijo Estado resultante tras un movimiento.
 * @return Un par (fila, columna) con la posición de la nueva pieza.
 */
std::pair<int, int> SacarMovimiento(const Tablero& padre, const Tablero &hijo){
    for(int f=0; f<padre.getFilas(); ++f)
        for(int c=0; c<padre.getColumnas(); ++c)
            if (padre.getCelda(f,c) == 0 && hijo.getCelda(f,c) != 0) 
                return {f, c};
    return {-1, -1};
}

/**
 * @brief Implementa un agente que juega de forma totalmente aleatoria.
 * @param tablero Estado actual del juego.
 * @return La jugada elegida al azar.
 */
std::pair<int, int> AgenteEstudiante::JuegaAleatorio(const Tablero& tablero) {

    // Calculo los tableros descendientes de tablero
    auto sucesores = tablero.getSucesores();

    // Si no tiene descendientes, paso el turno
    if (sucesores.empty()) return {-1, -1};

    // Elijo aleatoriamente uno de los descendientes
    int elegido = rand() % sucesores.size();

    // Saco el movimiento realizado comparando el tablero original con el elegido.
    std::pair<int,int> Mov = SacarMovimiento(tablero, sucesores[elegido]);

    return Mov;
}


/**
 * @brief Algoritmo de resolución completa para estados de final de juego.
 * Determina si una posición está matemáticamente ganada, perdida o empatada.
 * @param tablero Estado a evaluar.
 * @param Mov [Salida] La jugada óptima encontrada.
 * @return Resultado del análisis (VICTORIA, DERROTA o EMPATE).
 */
AgenteEstudiante::Resultado AgenteEstudiante::Status(const Tablero &tablero, std::pair<int,int> &Mov) {
    /* ============== Este trozo de código se tiene que quedar aquí  =============== */
    nodosVisitados++;
    /* ============== Empieza a partir de aquí tu implementación  =============== */

    int ganador = tablero.comprobarGanador();

    if (ganador == -1) {
        Mov = {-1, -1};
        return Resultado::EMPATE;
    }

    if (ganador != 0) {
        int jugador_actual = tablero.getJugadorTurno();

        if (ganador == jugador_actual)
            return Resultado::VICTORIA;
        else
            return Resultado::DERROTA;
    }

    auto sucesores = tablero.getSucesoresConMovimientos();

    if (sucesores.empty()) {
        Mov = {-1, -1};
        return Resultado::EMPATE;
    }

    std::pair<int,int> mejorEmpate = {-1, -1};
    std::pair<int,int> mejorDerrota = sucesores[0].second;

    for (const auto &par : sucesores) {
        const Tablero &hijo = par.first;
        const std::pair<int,int> &mov = par.second;

        std::pair<int,int> movHijo = {-1, -1};
        Resultado resultadoHijo = Status(hijo, movHijo);

        if (resultadoHijo == Resultado::DERROTA) {
            Mov = mov;
            return Resultado::VICTORIA;
        }

        if (resultadoHijo == Resultado::EMPATE && mejorEmpate.first == -1) {
            mejorEmpate = mov;
        }
    }

    if (mejorEmpate.first != -1) {
        Mov = mejorEmpate;
        return Resultado::EMPATE;
    }

    Mov = mejorDerrota;
    return Resultado::DERROTA;
}



/**
 * @brief Implementación del algoritmo Minimax clásico.
 * @param tablero Estado actual.
 * @param profundidad Nivel actual en el árbol de búsqueda.
 * @param prof_Max Límite de profundidad de la búsqueda.
 * @param Mov [Salida] La mejor jugada encontrada en la raíz.
 * @return Valor heurístico del estado.
 */
double AgenteEstudiante::minimax(const Tablero &tablero, int profundidad, int prof_Max, std::pair<int,int> &Mov) {
    nodosVisitados++;

    if (abortarBanda) return heuristica(tablero);

    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - inicioBusqueda).count() > tiempoMaxSegundos) {
        abortarBanda = true;
        return heuristica(tablero);
    }

    int ganador = tablero.comprobarGanador();

    if (ganador == id)
        return 1000000.0 - profundidad;
    else if (ganador != 0 && ganador != -1)
        return -1000000.0 + profundidad;
    else if (ganador == -1)
        return 0.0;

    if (profundidad >= prof_Max)
        return heuristica(tablero);

    auto sucesores = tablero.getSucesoresConMovimientos();

    if (sucesores.empty()) {
        Mov = {-1, -1};
        return heuristica(tablero);
    }

    bool esMax = (tablero.getJugadorTurno() == id);
    double mejorValor = esMax
        ? -std::numeric_limits<double>::infinity()
        : std::numeric_limits<double>::infinity();

    std::pair<int,int> mejorMov = sucesores[0].second;

    for (const auto &par : sucesores) {
        const Tablero &hijo = par.first;
        const std::pair<int,int> &mov = par.second;

        std::pair<int,int> dummy = {-1, -1};
        double valor = minimax(hijo, profundidad + 1, prof_Max, dummy);

        if (esMax) {
            if (valor > mejorValor) {
                mejorValor = valor;
                mejorMov = mov;
            }
        } else {
            if (valor < mejorValor) {
                mejorValor = valor;
                mejorMov = mov;
            }
        }
    }

    Mov = mejorMov;
    return mejorValor;
}


/**
 * @brief Punto de entrada para el juego inteligente.
 * @param tablero Estado actual del juego.
 * @return La jugada elegida por el algoritmo de búsqueda.
 */
std::pair<int, int> AgenteEstudiante::JuegaInteligente(const Tablero& tablero) {
    std::pair<int,int> Mov;

    double valor = alfaBeta(tablero, 0, profundidadMax, MenosInfinito, MasInfinito, Mov);
    std::cout << "Valor Minimax: " << valor << "\tJugada: (" << Mov.first << ", " << Mov.second << ")\n";
    return Mov;
}




/**
 * @brief Implementación del algoritmo Minimax con Poda Alfa-Beta.
 * @param tablero Estado actual.
 * @param profundidad Nivel actual en el árbol de búsqueda.
 * @param prof_Max Límite de profundidad de la búsqueda.
 * @param alfa Valor mínimo garantizado para el jugador MAX.
 * @param beta Valor máximo garantizado para el jugador MIN.
 * @param Mov [Salida] La mejor jugada encontrada en la raíz.
 * @return Valor heurístico del estado tras la poda.
 */
double AgenteEstudiante::alfaBeta(const Tablero &tablero, int profundidad, int prof_Max, double alfa, double beta, std::pair<int,int> &Mov) {
    nodosVisitados++;

    if (abortarBanda) return heuristica(tablero);

    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - inicioBusqueda).count() > tiempoMaxSegundos) {
        abortarBanda = true;
        return heuristica(tablero);
    }

    int ganador = tablero.comprobarGanador();

    if (ganador == id)
        return 1000000.0 - profundidad;
    else if (ganador != 0 && ganador != -1)
        return -1000000.0 + profundidad;
    else if (ganador == -1)
        return 0.0;

    if (profundidad >= prof_Max)
        return heuristica(tablero);

    auto sucesores = tablero.getSucesoresConMovimientos();

    if (sucesores.empty()) {
        Mov = {-1, -1};
        return heuristica(tablero);
    }

    bool esMax = (tablero.getJugadorTurno() == id);

    double mejorValor = esMax
        ? -std::numeric_limits<double>::infinity()
        : std::numeric_limits<double>::infinity();

    std::pair<int,int> mejorMov = sucesores[0].second;

    for (const auto &par : sucesores) {
        const Tablero &hijo = par.first;
        const std::pair<int,int> &mov = par.second;

        std::pair<int,int> dummy = {-1, -1};
        double valor = alfaBeta(hijo, profundidad + 1, prof_Max, alfa, beta, dummy);

        if (esMax) {
            if (valor > mejorValor) {
                mejorValor = valor;
                mejorMov = mov;
            }

            alfa = std::max(alfa, mejorValor);

            if (beta <= alfa)
                break;
        } else {
            if (valor < mejorValor) {
                mejorValor = valor;
                mejorMov = mov;
            }

            beta = std::min(beta, mejorValor);

            if (beta <= alfa)
                break;
        }
    }

    Mov = mejorMov;
    return mejorValor;
}

/**
 * @brief Función heurística para evaluar la calidad de un tablero.
 * @param tablero Estado a evaluar.
 * @return Puntuación numérica (positiva para ventaja de J1, negativa para J2).
 */
double AgenteEstudiante::heuristica(const Tablero& tablero) {
    switch(numHeuristica) {
        case 0: return heuristicaPrueba(tablero);
                break;
        case 1: return heuristica1(tablero);
                break;
        case 2: return heuristica2(tablero);
                break;
        default: return heuristica1(tablero);
    }
}

double AgenteEstudiante::heuristicaPrueba(const Tablero& tablero) {
    // n es el número de fichas en línea para ganar.
    int n = tablero.getNParaGanar();
    int oponente = (id == 1) ? 2 : 1;
    double score_positivo = 0;

    double score_negativo = 0;

    for (int f=0; f< tablero.getFilas(); f++ ){
        for (int c = 0; c< tablero.getColumnas(); c++){
            if (tablero.getCelda(f,c) != 0 ){
                int valor = tablero.getFilas()-abs(f-(tablero.getFilas()/2)) + tablero.getColumnas()-abs(c-(tablero.getColumnas()/2)); 
                if (tablero.getCelda(f,c) == id){
                  score_positivo += valor;
                 }
                else {
                  score_negativo += valor;
                }
            }
        }
    }

   
    return score_positivo - score_negativo;
}


double AgenteEstudiante::heuristica1(const Tablero& tablero) {
    int ganador = tablero.comprobarGanador();
    if (ganador == id) return 1000000;
    if (ganador == 3 - id) return -1000000;
    if (ganador == -1) return 0;

    int filas = tablero.getFilas();
    int columnas = tablero.getColumnas();
    int miId = id;
    int rivalId = 3 - id;
    int N = tablero.getNParaGanar();

    double score = 0.0;

    // Evaluar ventanas de N en horizontal, vertical y diagonales
    for (int f = 0; f < filas; ++f) {
        for (int c = 0; c < columnas; ++c) {
            // Horizontal
            if (c + N <= columnas) {
                std::vector<int> ventana;
                for (int k = 0; k < N; ++k)
                    ventana.push_back(tablero.getCelda(f, c + k));
                score += evaluaVentana(ventana, miId, rivalId);
            }
            // Vertical
            if (f + N <= filas) {
                std::vector<int> ventana;
                for (int k = 0; k < N; ++k)
                    ventana.push_back(tablero.getCelda(f + k, c));
                score += evaluaVentana(ventana, miId, rivalId);
            }
            // Diagonal principal
            if (f + N <= filas && c + N <= columnas) {
                std::vector<int> ventana;
                for (int k = 0; k < N; ++k)
                    ventana.push_back(tablero.getCelda(f + k, c + k));
                score += evaluaVentana(ventana, miId, rivalId);
            }
            // Diagonal secundaria
            if (f + N <= filas && c - N + 1 >= 0) {
                std::vector<int> ventana;
                for (int k = 0; k < N; ++k)
                    ventana.push_back(tablero.getCelda(f + k, c - k));
                score += evaluaVentana(ventana, miId, rivalId);
            }
        }
    }

    // Bonus por control del centro
    int centroFila = filas / 2;
    int centroCol = columnas / 2;
    for (int f = std::max(0, centroFila - 1); f <= std::min(filas - 1, centroFila + 1); ++f) {
        for (int c = std::max(0, centroCol - 1); c <= std::min(columnas - 1, centroCol + 1); ++c) {
            if (tablero.getCelda(f, c) == miId) score += 15;
            else if (tablero.getCelda(f, c) == rivalId) score -= 15;
        }
    }

    return score;
}

double AgenteEstudiante::heuristica2(const Tablero& tablero) {
    //A implementar por el estudiante
return 0;
}
