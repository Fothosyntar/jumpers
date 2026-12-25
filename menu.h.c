#ifndef MENU_H
#define MENU_H

#define NUM_LOGROS 8

typedef struct {
    int partidas;
    int victorias;
    int derrotasTiempo;
    int derrotasVidas;
    int mejorTotalCables;
    int mejorNivel;              /* 0..3 */
    int logros[NUM_LOGROS];      /* 0/1 */
} Estadisticas;

/* Nivel seleccionado en el menú principal (1, 2 o 3) */
extern int nivelInicialSeleccionado;

/* Estadísticas globales (récords y logros) */
extern Estadisticas g_estadisticas;

/* Primera vez: historia y luego menú */
int mostrar_intro_y_menu(void);

/* Al regresar desde el juego: solo menú */
int mostrar_menu(void);

/* Récords / logros */
void cargar_estadisticas(void);
void guardar_estadisticas(void);
void registrar_logro(int idx);

#endif