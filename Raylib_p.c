/* Mini juego: Robo de Cables Jumpers en la clase de Osorio — raylib (3 niveles)
 * Archivos esperados en resources/:
 *   jugador.png, jugador_reaccion_final.png, coin.png,
 *   primer_peligro.png, segundo_peligro.png, peligro_legendario.png,
 *   escombro_1.png, escombro_2_vertical.png, escombro_3_horizontal.png,
 *   power_up1.png, power_up2.png,
 *   coin.mp3, fail.mp3, pisada.mp3, music-audio.mp3
 */

#include "raylib.h"
#include "menu.h.c"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Colores extra usados en el HUD */
#define NEON_PINK (Color){ 255, 70, 160, 255 }
#define CYAN      (Color){ 0, 240, 255, 255 }

#define VIDAS_MAX      3
#define MAX_OBSTACULOS 3
#define MAX_PELIGROS   3
#define MAX_NIVELES    3

typedef enum { JUGANDO, NIVEL_COMPLETADO, GANADO, PERDIDO } EstadoJuego;

typedef struct {
    Texture2D tex;
    Vector2   pos;
    Vector2   vel;
    float     w, h;
    float     radio;
    float     minX, maxX, minY, maxY;
} Peligro;

typedef struct {
    const char *nombre;
    float tiempoClase;
    int   cablesMinimos;

    Vector2 centrosEsc[MAX_OBSTACULOS];
    float maxW_esc[MAX_OBSTACULOS];
    float maxH_esc[MAX_OBSTACULOS];
    float factorColW[MAX_OBSTACULOS];
    float factorColH[MAX_OBSTACULOS];

    Vector2 peligroInitPos[MAX_PELIGROS];
    Vector2 peligroInitVel[MAX_PELIGROS];
    float minX[MAX_PELIGROS], maxX[MAX_PELIGROS];
    float minY[MAX_PELIGROS], maxY[MAX_PELIGROS];
    float peligroEscala;
} NivelConfig;

/* ============================================================
 *  CONFIGURACIÓN DE LOS 3 NIVELES
 * ============================================================ */
static const NivelConfig NIVELES[MAX_NIVELES] = {
    /* Nivel 1: Laboratorio Básico — mínimo 6 jumpers */
    {
        "Laboratorio Basico",
        50.0f,
        6,
        { { 330.0f, 275.0f }, { 685.0f, 365.0f }, { 325.0f, 495.0f } },
        { 170.0f,  90.0f, 150.0f },
        { 110.0f, 195.0f, 105.0f },
        { 0.78f, 0.38f, 0.78f },
        { 0.78f, 0.82f, 0.78f },
        { { 180.0f, 140.0f }, { 820.0f, 600.0f }, { 875.0f, 190.0f } },
        { { 210.0f,   0.0f }, {-200.0f,   0.0f }, {   0.0f, 170.0f } },
        { 175.0f, 175.0f, 870.0f },
        { 865.0f, 865.0f, 870.0f },
        { 138.0f, 598.0f, 155.0f },
        { 138.0f, 598.0f, 585.0f },
        88.0f
    },

    /* Nivel 2: Pasillo de Entregas — mínimo 8 jumpers */
    {
        "Pasillo de Entregas",
        45.0f,
        8,
        { { 520.0f, 200.0f }, { 360.0f, 440.0f }, { 700.0f, 490.0f } },
        { 190.0f,  85.0f, 160.0f },
        { 100.0f, 190.0f, 100.0f },
        { 0.78f, 0.38f, 0.78f },
        { 0.78f, 0.82f, 0.78f },
        { { 760.0f, 145.0f }, { 820.0f, 560.0f }, { 260.0f, 595.0f } },
        { {-285.0f,   0.0f }, {   0.0f,-225.0f }, { 265.0f,   0.0f } },
        { 140.0f, 820.0f, 140.0f },
        { 870.0f, 820.0f, 860.0f },
        { 145.0f, 145.0f, 595.0f },
        { 145.0f, 580.0f, 595.0f },
        94.0f
    },

    /* Nivel 3: Examen Final — mínimo 10 jumpers */
    {
        "Examen Final",
        40.0f,
        10,
        { { 300.0f, 220.0f }, { 660.0f, 340.0f }, { 470.0f, 530.0f } },
        { 170.0f,  85.0f, 165.0f },
        { 100.0f, 210.0f, 100.0f },
        { 0.78f, 0.38f, 0.78f },
        { 0.78f, 0.82f, 0.78f },
        { { 200.0f, 140.0f }, { 840.0f, 590.0f }, { 180.0f, 160.0f } },
        { { 335.0f,   0.0f }, {-320.0f,   0.0f }, { 210.0f, 230.0f } },
        { 140.0f, 140.0f, 120.0f },
        { 880.0f, 880.0f, 860.0f },
        { 140.0f, 590.0f, 140.0f },
        { 140.0f, 590.0f, 580.0f },
        98.0f
    }
};

/* Premio según total de jumpers al ganar */
static const char *premio_por_cables(int total)
{
    if (total >= 35) return "Leyenda de Electronica Digital";
    if (total >= 25) return "Maestro de Jumpers";
    if (total >= 15) return "Tecnico en formacion";
    return "Aprendiz de cables";
}

static float distancia(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

static float calcular_escala_rect(Texture2D tex, float maxW, float maxH)
{
    if (tex.width <= 0 || tex.height <= 0) return 1.0f;
    float sx = maxW / (float)tex.width;
    float sy = maxH / (float)tex.height;
    return (sx < sy) ? sx : sy;
}

static void dibujar_centrada(Texture2D tex, Vector2 pos, float w, float h,
                             bool voltearIzq, Color tint)
{
    if (!IsTextureValid(tex)) return;

    Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
    if (voltearIzq) src.width = -src.width;

    Rectangle dst = { pos.x, pos.y, w, h };
    Vector2 origen = { w / 2.0f, h / 2.0f };

    DrawTexturePro(tex, src, dst, origen, 0.0f, tint);
}

static void dibujar_sombra(Vector2 pos, float radioX, float radioY)
{
    DrawEllipse((int)pos.x, (int)(pos.y + radioY * 0.85f),
                (int)(radioX * 0.85f), (int)(radioY * 0.35f),
                (Color){ 25, 15, 40, 95 });
}

static Vector2 nueva_posicion_cable(const Rectangle *colisiones,
                                    const Peligro *peligros,
                                    Vector2 jugadorPos,
                                    Rectangle area)
{
    float minX = area.x + 55.0f;
    float maxX = area.x + area.width  - 55.0f;
    float minY = area.y + 55.0f;
    float maxY = area.y + area.height - 55.0f;

    for (int intento = 0; intento < 800; intento++) {
        float x = (float)GetRandomValue((int)minX, (int)maxX);
        float y = (float)GetRandomValue((int)minY, (int)maxY);

        Vector2 p = { x, y };
        int valido = 1;

        if (distancia(p, jugadorPos) < 150.0f) valido = 0;

        for (int i = 0; i < MAX_OBSTACULOS && valido; i++) {
            Rectangle r = { colisiones[i].x - 32, colisiones[i].y - 32,
                            colisiones[i].width + 64, colisiones[i].height + 64 };
            if (CheckCollisionPointRec(p, r)) valido = 0;
        }

        for (int i = 0; i < MAX_PELIGROS && valido; i++) {
            if (distancia(p, peligros[i].pos) < 115.0f) valido = 0;
        }

        if (valido) return p;
    }
    return (Vector2){ area.x + area.width * 0.5f, area.y + area.height * 0.5f };
}

static Vector2 nueva_posicion_powerup(const Rectangle *colisiones,
                                      const Peligro *peligros,
                                      Vector2 jugadorPos,
                                      Vector2 cablePos,
                                      Rectangle area)
{
    float minX = area.x + 60.0f;
    float maxX = area.x + area.width  - 60.0f;
    float minY = area.y + 60.0f;
    float maxY = area.y + area.height - 60.0f;

    for (int intento = 0; intento < 800; intento++) {
        float x = (float)GetRandomValue((int)minX, (int)maxX);
        float y = (float)GetRandomValue((int)minY, (int)maxY);

        Vector2 p = { x, y };
        int valido = 1;

        if (distancia(p, jugadorPos) < 170.0f) valido = 0;
        if (distancia(p, cablePos) < 110.0f)   valido = 0;

        for (int i = 0; i < MAX_OBSTACULOS && valido; i++) {
            Rectangle r = { colisiones[i].x - 35, colisiones[i].y - 35,
                            colisiones[i].width + 70, colisiones[i].height + 70 };
            if (CheckCollisionPointRec(p, r)) valido = 0;
        }

        for (int i = 0; i < MAX_PELIGROS && valido; i++) {
            if (distancia(p, peligros[i].pos) < 125.0f) valido = 0;
        }

        if (valido) return p;
    }
    return (Vector2){ area.x + area.width * 0.5f, area.y + area.height * 0.5f };
}

/* Configura escombros y límites de peligros según el nivel */
static void cargar_nivel(int idx,
                         const Texture2D *texEscombros,
                         const Texture2D *texturasPeligro,
                         Vector2 *centrosEscombros,
                         float *escombroW, float *escombroH,
                         Rectangle *colisiones,
                         Peligro *peligros)
{
    const NivelConfig *cfg = &NIVELES[idx];

    for (int i = 0; i < MAX_OBSTACULOS; i++) {
        centrosEscombros[i] = cfg->centrosEsc[i];

        if (IsTextureValid(texEscombros[i])) {
            float esc = calcular_escala_rect(texEscombros[i],
                                             cfg->maxW_esc[i],
                                             cfg->maxH_esc[i]);
            escombroW[i] = texEscombros[i].width  * esc;
            escombroH[i] = texEscombros[i].height * esc;
        } else {
            escombroW[i] = cfg->maxW_esc[i];
            escombroH[i] = cfg->maxH_esc[i];
        }

        float colW = escombroW[i] * cfg->factorColW[i];
        float colH = escombroH[i] * cfg->factorColH[i];

        colisiones[i] = (Rectangle){
            centrosEscombros[i].x - colW / 2.0f,
            centrosEscombros[i].y - colH / 2.0f,
            colW,
            colH
        };
    }

    for (int i = 0; i < MAX_PELIGROS; i++) {
        peligros[i].tex = texturasPeligro[i];

        if (IsTextureValid(peligros[i].tex)) {
            float esc = calcular_escala_rect(peligros[i].tex,
                                             cfg->peligroEscala,
                                             cfg->peligroEscala);
            peligros[i].w = peligros[i].tex.width  * esc;
            peligros[i].h = peligros[i].tex.height * esc;
        } else {
            peligros[i].w = cfg->peligroEscala;
            peligros[i].h = cfg->peligroEscala;
        }

        peligros[i].radio = ((peligros[i].w > peligros[i].h)
                             ? peligros[i].w : peligros[i].h) * 0.38f;
        peligros[i].minX = cfg->minX[i];
        peligros[i].maxX = cfg->maxX[i];
        peligros[i].minY = cfg->minY[i];
        peligros[i].maxY = cfg->maxY[i];
    }
}

/* Reinicia el estado dinámico de la partida para el nivel indicado */
static void iniciar_nivel(int nivelIdx,
                          Vector2 *pos, bool *mirandoIzq,
                          float *tiempo, int *vidas,
                          int *cablesNivel, int *cablesTotales,
                          bool resetTotales,
                          float *reaccionTimer, float *invulTimer,
                          float *flashRojo, float *pisadaTimer,
                          bool *powerUpActivo, int *powerUpTipo,
                          Vector2 *powerUpPos, int *proximoPowerUp,
                          float *atravesarTimer, float *velocidadTimer,
                          Peligro *peligros, const Rectangle *colisiones,
                          Vector2 *cablePos, Rectangle area)
{
    const NivelConfig *cfg = &NIVELES[nivelIdx];

    *tiempo = cfg->tiempoClase;
    *vidas = VIDAS_MAX;
    *cablesNivel = 0;
    if (resetTotales) *cablesTotales = 0;

    *pos = (Vector2){ area.x + 85.0f, area.y + area.height * 0.52f };
    *mirandoIzq = false;
    *reaccionTimer = 0.0f;
    *invulTimer = 0.0f;
    *flashRojo = 0.0f;
    *pisadaTimer = 0.0f;

    *powerUpActivo = false;
    *powerUpTipo = 0;
    *powerUpPos = (Vector2){ area.x + area.width * 0.5f,
                             area.y + area.height * 0.5f };
    *atravesarTimer = 0.0f;
    *velocidadTimer = 0.0f;

    *proximoPowerUp = GetRandomValue(3, 6);

    for (int i = 0; i < MAX_PELIGROS; i++) {
        peligros[i].pos = cfg->peligroInitPos[i];
        peligros[i].vel = cfg->peligroInitVel[i];
    }

    *cablePos = nueva_posicion_cable(colisiones, peligros, *pos, area);
}

int main(void)
{
    const int W = 1000;
    const int H = 680;

    srand((unsigned)time(NULL));

    InitWindow(W, H, "Robo de Cables Jumpers — Clase de Osorio");
    InitAudioDevice();
    SetTargetFPS(60);

    cargar_estadisticas();

    /* ---------- INTRO Y MENÚ PRINCIPAL ---------- */
    if (!mostrar_intro_y_menu()) {
        CloseAudioDevice();
        CloseWindow();
        return 0;
    }

    /* ---------- 1. Cargar texturas ---------- */
    Texture2D texJugador         = LoadTexture("resources/jugador.png");
    Texture2D texJugadorReaccion = LoadTexture("resources/jugador_reaccion_final.png");
    Texture2D texCable           = LoadTexture("resources/coin.png");

    Texture2D texPeligro1 = LoadTexture("resources/primer_peligro.png");
    Texture2D texPeligro2 = LoadTexture("resources/segundo_peligro.png");
    Texture2D texPeligro3 = LoadTexture("resources/peligro_legendario.png");

    Texture2D texEscombros[MAX_OBSTACULOS] = {
        LoadTexture("resources/escombro_1.png"),
        LoadTexture("resources/escombro_2_vertical.png"),
        LoadTexture("resources/escombro_3_horizontal.png")
    };

    Texture2D texPowerUp1 = LoadTexture("resources/power_up1.png");
    Texture2D texPowerUp2 = LoadTexture("resources/power_up2.png");

    if (!IsTextureValid(texJugador))         TraceLog(LOG_WARNING, "Falta resources/jugador.png");
    if (!IsTextureValid(texJugadorReaccion)) TraceLog(LOG_WARNING, "Falta resources/jugador_reaccion_final.png");
    if (!IsTextureValid(texCable))           TraceLog(LOG_WARNING, "Falta resources/coin.png");
    if (!IsTextureValid(texPeligro1))        TraceLog(LOG_WARNING, "Falta resources/primer_peligro.png");
    if (!IsTextureValid(texPeligro2))        TraceLog(LOG_WARNING, "Falta resources/segundo_peligro.png");
    if (!IsTextureValid(texPeligro3))        TraceLog(LOG_WARNING, "Falta resources/peligro_legendario.png");
    if (!IsTextureValid(texPowerUp1))        TraceLog(LOG_WARNING, "Falta resources/power_up1.png");
    if (!IsTextureValid(texPowerUp2))        TraceLog(LOG_WARNING, "Falta resources/power_up2.png");

    for (int i = 0; i < MAX_OBSTACULOS; i++) {
        if (!IsTextureValid(texEscombros[i]))
            TraceLog(LOG_WARNING, "Falta textura de escombro %d", i + 1);
    }

    /* ---------- 2. Cargar sonidos y música ---------- */
    Sound sndCoin   = LoadSound("resources/coin.mp3");
    Sound sndFail   = LoadSound("resources/fail.mp3");
    Sound sndPisada = LoadSound("resources/pisada.mp3");

    Music musicaFondo = LoadMusicStream("resources/music-audio.mp3");

    if (!IsSoundValid(sndCoin))   TraceLog(LOG_WARNING, "Falta resources/coin.mp3");
    if (!IsSoundValid(sndFail))   TraceLog(LOG_WARNING, "Falta resources/fail.mp3");
    if (!IsSoundValid(sndPisada)) TraceLog(LOG_WARNING, "Falta resources/pisada.mp3");
    if (!IsMusicValid(musicaFondo)) TraceLog(LOG_WARNING, "Falta resources/music-audio.mp3");

    SetSoundVolume(sndPisada, 0.38f);
    SetSoundVolume(sndCoin,   0.80f);
    SetSoundVolume(sndFail,   0.40f);

    musicaFondo.looping = true;
    SetMusicVolume(musicaFondo, 0.04f);

    /* ---------- 3. Escalas ---------- */
    float escJug = calcular_escala_rect(texJugador, 140.0f, 140.0f);
    float jugW = texJugador.width * escJug;
    float jugH = texJugador.height * escJug;

    float escReac = calcular_escala_rect(texJugadorReaccion, 140.0f, 140.0f);
    float reacW = texJugadorReaccion.width * escReac;
    float reacH = texJugadorReaccion.height * escReac;

    float escCable = calcular_escala_rect(texCable, 58.0f, 58.0f);
    float cableW = texCable.width * escCable;
    float cableH = texCable.height * escCable;

    float escPow1 = calcular_escala_rect(texPowerUp1, 68.0f, 68.0f);
    float powW = texPowerUp1.width * escPow1;
    float powH = texPowerUp1.height * escPow1;

    float escPow2 = calcular_escala_rect(texPowerUp2, 68.0f, 68.0f);
    float powW2 = texPowerUp2.width * escPow2;
    float powH2 = texPowerUp2.height * escPow2;

    /* ---------- 4. Mapa mutable según nivel ---------- */
    const Rectangle AREA = { 24.0f, 88.0f, W - 48.0f, H - 110.0f };

    Vector2 centrosEscombros[MAX_OBSTACULOS];
    float escombroW[MAX_OBSTACULOS];
    float escombroH[MAX_OBSTACULOS];
    Rectangle colisiones[MAX_OBSTACULOS];

    Peligro peligros[MAX_PELIGROS];
    Texture2D texturasPeligro[MAX_PELIGROS] = {
        texPeligro1, texPeligro2, texPeligro3
    };

    /* ---------- 5. Estado de partida ---------- */
    int nivelActual = nivelInicialSeleccionado - 1;
    if (nivelActual < 0 || nivelActual >= MAX_NIVELES) nivelActual = 0;

    EstadoJuego estado;
    float tiempoRestante;
    int cablesNivel = 0;
    int cablesTotales = 0;
    bool perdidoPorMinimo = false;

    /* Banderas para logros durante una partida completa */
    bool sinDanioEnPartida = true;
    bool usoAtravesar = false;
    bool usoVelocidad = false;

    int vidas;
    Vector2 pos;
    bool mirandoIzq;
    float reaccionTimer;
    float invulnerableTimer;
    float flashRojo;
    float pisadaTimer;

    bool powerUpActivo;
    int powerUpTipo;
    Vector2 powerUpPos;
    int proximoPowerUpCable;
    float atravesarTimer;
    float velocidadTimer;

    Vector2 cablePos;

    const float VELOCIDAD         = 255.0f;
    const float MULT_VELOCIDAD    = 1.50f;
    const float REACCION_DURACION = 1.0f;
    const float PISADA_INTERVALO  = 0.30f;
    const float INVUL_DURACION    = 1.2f;
    const float POWERUP_DURACION  = 6.0f;

    /* Preparar nivel elegido */
    cargar_nivel(nivelActual, texEscombros, texturasPeligro,
                 centrosEscombros, escombroW, escombroH,
                 colisiones, peligros);

    estado = JUGANDO;
    perdidoPorMinimo = false;
    sinDanioEnPartida = true;
    usoAtravesar = false;
    usoVelocidad = false;
    iniciar_nivel(nivelActual, &pos, &mirandoIzq, &tiempoRestante,
                  &vidas, &cablesNivel, &cablesTotales, true,
                  &reaccionTimer, &invulnerableTimer, &flashRojo, &pisadaTimer,
                  &powerUpActivo, &powerUpTipo, &powerUpPos, &proximoPowerUpCable,
                  &atravesarTimer, &velocidadTimer,
                  peligros, colisiones, &cablePos, AREA);

    bool musicaPausada = false;
    if (IsMusicValid(musicaFondo)) {
        PlayMusicStream(musicaFondo);
    }

    /* Botón para regresar al menú */
    const Rectangle BTN_MENU = { W - 140.0f, 46.0f, 118.0f, 26.0f };

    /* =========================================================== */
    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        /* ---------- Regresar al menú: ESC, M o clic en el botón ---------- */
        bool hoverMenu = CheckCollisionPointRec(GetMousePosition(), BTN_MENU);
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M) ||
            (hoverMenu && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {

            if (IsMusicValid(musicaFondo)) PauseMusicStream(musicaFondo);

            if (!mostrar_menu()) break;          /* eligió SALIR */

            /* Eligió JUGAR: empezar desde el nivel seleccionado en el menú */
            nivelActual = nivelInicialSeleccionado - 1;
            if (nivelActual < 0 || nivelActual >= MAX_NIVELES) nivelActual = 0;

            cargar_nivel(nivelActual, texEscombros, texturasPeligro,
                         centrosEscombros, escombroW, escombroH,
                         colisiones, peligros);

            estado = JUGANDO;
            perdidoPorMinimo = false;
            sinDanioEnPartida = true;
            usoAtravesar = false;
            usoVelocidad = false;
            iniciar_nivel(nivelActual, &pos, &mirandoIzq, &tiempoRestante,
                          &vidas, &cablesNivel, &cablesTotales, true,
                          &reaccionTimer, &invulnerableTimer, &flashRojo, &pisadaTimer,
                          &powerUpActivo, &powerUpTipo, &powerUpPos, &proximoPowerUpCable,
                          &atravesarTimer, &velocidadTimer,
                          peligros, colisiones, &cablePos, AREA);

            if (IsMusicValid(musicaFondo)) {
                StopMusicStream(musicaFondo);
                PlayMusicStream(musicaFondo);
            }
            musicaPausada = false;
            continue;
        }

        /* Música */
        if (estado == JUGANDO) {
            if (IsMusicValid(musicaFondo)) {
                if (musicaPausada) {
                    ResumeMusicStream(musicaFondo);
                    musicaPausada = false;
                }
                UpdateMusicStream(musicaFondo);
            }
        } else {
            if (!musicaPausada && IsMusicValid(musicaFondo)) {
                PauseMusicStream(musicaFondo);
                musicaPausada = true;
            }
        }

        /* R: reiniciar desde el nivel seleccionado en el menú */
        if (IsKeyPressed(KEY_R)) {
            nivelActual = nivelInicialSeleccionado - 1;
            if (nivelActual < 0 || nivelActual >= MAX_NIVELES) nivelActual = 0;

            cargar_nivel(nivelActual, texEscombros, texturasPeligro,
                         centrosEscombros, escombroW, escombroH,
                         colisiones, peligros);
            estado = JUGANDO;
            perdidoPorMinimo = false;
            sinDanioEnPartida = true;
            usoAtravesar = false;
            usoVelocidad = false;
            iniciar_nivel(nivelActual, &pos, &mirandoIzq, &tiempoRestante,
                          &vidas, &cablesNivel, &cablesTotales, true,
                          &reaccionTimer, &invulnerableTimer, &flashRojo, &pisadaTimer,
                          &powerUpActivo, &powerUpTipo, &powerUpPos, &proximoPowerUpCable,
                          &atravesarTimer, &velocidadTimer,
                          peligros, colisiones, &cablePos, AREA);
        }

        /* ENTER / ESPACIO en pantallas de fin */
        if (estado != JUGANDO &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) {

            if (estado == NIVEL_COMPLETADO) {
                nivelActual++;
                cargar_nivel(nivelActual, texEscombros, texturasPeligro,
                             centrosEscombros, escombroW, escombroH,
                             colisiones, peligros);
                estado = JUGANDO;
                perdidoPorMinimo = false;
                iniciar_nivel(nivelActual, &pos, &mirandoIzq, &tiempoRestante,
                              &vidas, &cablesNivel, &cablesTotales, false,
                              &reaccionTimer, &invulnerableTimer, &flashRojo, &pisadaTimer,
                              &powerUpActivo, &powerUpTipo, &powerUpPos, &proximoPowerUpCable,
                              &atravesarTimer, &velocidadTimer,
                              peligros, colisiones, &cablePos, AREA);
            } else {
                /* GANADO o PERDIDO: reiniciar desde el nivel elegido en el menú */
                nivelActual = nivelInicialSeleccionado - 1;
                if (nivelActual < 0 || nivelActual >= MAX_NIVELES) nivelActual = 0;

                cargar_nivel(nivelActual, texEscombros, texturasPeligro,
                             centrosEscombros, escombroW, escombroH,
                             colisiones, peligros);
                estado = JUGANDO;
                perdidoPorMinimo = false;
                sinDanioEnPartida = true;
                usoAtravesar = false;
                usoVelocidad = false;
                iniciar_nivel(nivelActual, &pos, &mirandoIzq, &tiempoRestante,
                              &vidas, &cablesNivel, &cablesTotales, true,
                              &reaccionTimer, &invulnerableTimer, &flashRojo, &pisadaTimer,
                              &powerUpActivo, &powerUpTipo, &powerUpPos, &proximoPowerUpCable,
                              &atravesarTimer, &velocidadTimer,
                              peligros, colisiones, &cablePos, AREA);
            }
        }

        if (estado == JUGANDO)
        {
            tiempoRestante -= dt;
            if (tiempoRestante <= 0.0f) {
                tiempoRestante = 0.0f;
                PlaySound(sndCoin);

                int minReq = NIVELES[nivelActual].cablesMinimos;
                if (cablesNivel >= minReq) {
                    if (nivelActual < MAX_NIVELES - 1) {
                        estado = NIVEL_COMPLETADO;

                        if (nivelActual == 0) registrar_logro(1); /* Nivel 1 aprobado */
                        if (nivelActual == 1) registrar_logro(2); /* Nivel 2 aprobado */
                        if (g_estadisticas.mejorNivel < nivelActual + 1)
                            g_estadisticas.mejorNivel = nivelActual + 1;
                        guardar_estadisticas();
                    } else {
                        estado = GANADO;

                        g_estadisticas.partidas++;
                        g_estadisticas.victorias++;
                        if (cablesTotales > g_estadisticas.mejorTotalCables)
                            g_estadisticas.mejorTotalCables = cablesTotales;
                        if (g_estadisticas.mejorNivel < 3)
                            g_estadisticas.mejorNivel = 3;

                        registrar_logro(3); /* Aprobaste la clase */
                        if (cablesTotales >= 35) registrar_logro(5); /* Leyenda */
                        if (sinDanioEnPartida)   registrar_logro(6); /* Intacto */
                        guardar_estadisticas();
                    }
                } else {
                    perdidoPorMinimo = true;
                    estado = PERDIDO;

                    g_estadisticas.partidas++;
                    g_estadisticas.derrotasTiempo++;
                    guardar_estadisticas();
                }
            }

            bool teclaPulsada =
                IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D) ||
                IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A) ||
                IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S) ||
                IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W);

            Vector2 dir = { 0, 0 };
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dir.x += 1;
            if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) dir.x -= 1;
            if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) dir.y += 1;
            if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) dir.y -= 1;

            if (dir.x != 0 && dir.y != 0) {
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
                dir.x /= len;
                dir.y /= len;
            }

            if (dir.x < 0) mirandoIzq = true;
            if (dir.x > 0) mirandoIzq = false;

            if (reaccionTimer > 0) {
                reaccionTimer -= dt;
                if (reaccionTimer < 0) reaccionTimer = 0;
            }
            if (invulnerableTimer > 0) {
                invulnerableTimer -= dt;
                if (invulnerableTimer < 0) invulnerableTimer = 0;
            }
            if (flashRojo > 0) {
                flashRojo -= dt;
                if (flashRojo < 0) flashRojo = 0;
            }
            if (atravesarTimer > 0) {
                atravesarTimer -= dt;
                if (atravesarTimer < 0) atravesarTimer = 0;
            }
            if (velocidadTimer > 0) {
                velocidadTimer -= dt;
                if (velocidadTimer < 0) velocidadTimer = 0;
            }

            float velActual = VELOCIDAD * ((velocidadTimer > 0) ? MULT_VELOCIDAD : 1.0f);
            bool atraviesa = (atravesarTimer > 0.0f);

            float mitadW = ((reacW > jugW) ? reacW : jugW) / 2.0f;
            float mitadH = ((reacH > jugH) ? reacH : jugH) / 2.0f;
            float radioJug = ((mitadW < mitadH) ? mitadW : mitadH) * 0.62f;

            float nuevaX = pos.x + dir.x * velActual * dt;
            Vector2 pruebaX = { nuevaX, pos.y };
            int chocaX = 0;
            if (pruebaX.x - mitadW < AREA.x || pruebaX.x + mitadW > AREA.x + AREA.width) chocaX = 1;
            if (!atraviesa) {
                for (int i = 0; i < MAX_OBSTACULOS && !chocaX; i++) {
                    if (CheckCollisionCircleRec(pruebaX, radioJug, colisiones[i])) chocaX = 1;
                }
            }
            if (!chocaX) pos.x = nuevaX;

            float nuevaY = pos.y + dir.y * velActual * dt;
            Vector2 pruebaY = { pos.x, nuevaY };
            int chocaY = 0;
            if (pruebaY.y - mitadH < AREA.y || pruebaY.y + mitadH > AREA.y + AREA.height) chocaY = 1;
            if (!atraviesa) {
                for (int i = 0; i < MAX_OBSTACULOS && !chocaY; i++) {
                    if (CheckCollisionCircleRec(pruebaY, radioJug, colisiones[i])) chocaY = 1;
                }
            }
            if (!chocaY) pos.y = nuevaY;

            if (teclaPulsada) {
                pisadaTimer -= dt;
                if (pisadaTimer <= 0) {
                    PlaySound(sndPisada);
                    pisadaTimer = PISADA_INTERVALO;
                }
            } else {
                pisadaTimer = 0.0f;
            }

            /* Mover peligros */
            for (int i = 0; i < MAX_PELIGROS; i++) {
                peligros[i].pos.x += peligros[i].vel.x * dt;
                peligros[i].pos.y += peligros[i].vel.y * dt;

                if (peligros[i].pos.x < peligros[i].minX) {
                    peligros[i].pos.x = peligros[i].minX;
                    peligros[i].vel.x *= -1;
                }
                if (peligros[i].pos.x > peligros[i].maxX) {
                    peligros[i].pos.x = peligros[i].maxX;
                    peligros[i].vel.x *= -1;
                }
                if (peligros[i].pos.y < peligros[i].minY) {
                    peligros[i].pos.y = peligros[i].minY;
                    peligros[i].vel.y *= -1;
                }
                if (peligros[i].pos.y > peligros[i].maxY) {
                    peligros[i].pos.y = peligros[i].maxY;
                    peligros[i].vel.y *= -1;
                }
            }

            /* Robar cable jumper */
            if (distancia(pos, cablePos) < cableW * 0.45f + radioJug) {
                cablesNivel++;
                cablesTotales++;
                PlaySound(sndCoin);
                reaccionTimer = REACCION_DURACION;
                cablePos = nueva_posicion_cable(colisiones, peligros, pos, AREA);

                if (cablesTotales >= 1)  registrar_logro(0); /* Primer cable */
                if (cablesTotales >= 20) registrar_logro(4); /* Rata de laboratorio */

                if (!powerUpActivo && cablesNivel >= proximoPowerUpCable) {
                    powerUpActivo = true;
                    powerUpTipo = GetRandomValue(0, 1);
                    powerUpPos = nueva_posicion_powerup(colisiones, peligros, pos,
                                                        cablePos, AREA);
                    proximoPowerUpCable = cablesNivel + GetRandomValue(4, 8);
                }
            }

            /* Recoger power-up */
            if (powerUpActivo) {
                float radioPow = ((powerUpTipo == 0) ? powW : powW2) * 0.45f;
                if (distancia(pos, powerUpPos) < radioPow + radioJug) {
                    powerUpActivo = false;
                    PlaySound(sndCoin);
                    if (powerUpTipo == 0) {
                        atravesarTimer = POWERUP_DURACION;
                        usoAtravesar = true;
                    } else {
                        velocidadTimer = POWERUP_DURACION;
                        usoVelocidad = true;
                    }
                    if (usoAtravesar && usoVelocidad) registrar_logro(7);
                }
            }

            /* Colisión con peligros */
            if (invulnerableTimer <= 0.0f) {
                for (int i = 0; i < MAX_PELIGROS; i++) {
                    if (CheckCollisionCircles(pos, radioJug * 0.90f,
                                              peligros[i].pos, peligros[i].radio)) {
                        vidas--;
                        sinDanioEnPartida = false;
                        PlaySound(sndFail);
                        flashRojo = 0.35f;
                        invulnerableTimer = INVUL_DURACION;
                        pos = (Vector2){ AREA.x + 85.0f, AREA.y + AREA.height * 0.52f };

                        if (vidas <= 0) {
                            vidas = 0;
                            perdidoPorMinimo = false;
                            estado = PERDIDO;

                            g_estadisticas.partidas++;
                            g_estadisticas.derrotasVidas++;
                            guardar_estadisticas();
                        }
                        break;
                    }
                }
            }
        }

        /* =========================== DIBUJO =========================== */
        BeginDrawing();

        if (flashRojo > 0)
            ClearBackground((Color){ 255, 185, 205, 255 });
        else
            ClearBackground((Color){ 82, 55, 120, 255 });

        for (int x = (int)AREA.x; x < (int)(AREA.x + AREA.width); x += 64)
            DrawLine(x, (int)AREA.y, x, (int)(AREA.y + AREA.height),
                     (Color){ 68, 44, 102, 255 });
        for (int y = (int)AREA.y; y < (int)(AREA.y + AREA.height); y += 64)
            DrawLine((int)AREA.x, y, (int)(AREA.x + AREA.width), y,
                     (Color){ 68, 44, 102, 255 });

        DrawRectangleLinesEx(AREA, 4, (Color){ 52, 32, 78, 255 });

        for (int i = 0; i < MAX_OBSTACULOS; i++) {
            if (IsTextureValid(texEscombros[i])) {
                dibujar_centrada(texEscombros[i], centrosEscombros[i],
                                 escombroW[i], escombroH[i], false, WHITE);
            } else {
                DrawRectangleRec(colisiones[i], (Color){ 115, 115, 125, 255 });
                DrawRectangleLinesEx(colisiones[i], 3, DARKGRAY);
            }
        }

        if (IsTextureValid(texCable)) {
            dibujar_sombra(cablePos, cableW * 0.40f, cableH * 0.40f);
            dibujar_centrada(texCable, cablePos, cableW, cableH, false, WHITE);
        } else {
            DrawCircleV(cablePos, 20, GOLD);
            DrawCircleLines((int)cablePos.x, (int)cablePos.y, 20, ORANGE);
        }

        if (powerUpActivo) {
            float pw = (powerUpTipo == 0) ? powW  : powW2;
            float ph = (powerUpTipo == 0) ? powH  : powH2;
            Texture2D tp = (powerUpTipo == 0) ? texPowerUp1 : texPowerUp2;

            dibujar_sombra(powerUpPos, pw * 0.42f, ph * 0.42f);
            if (IsTextureValid(tp)) {
                dibujar_centrada(tp, powerUpPos, pw, ph, false, WHITE);
            } else {
                DrawCircleV(powerUpPos, 24, (powerUpTipo == 0) ? SKYBLUE : ORANGE);
            }
        }

        for (int i = 0; i < MAX_PELIGROS; i++) {
            dibujar_sombra(peligros[i].pos, peligros[i].w * 0.40f,
                           peligros[i].h * 0.40f);

            if (IsTextureValid(peligros[i].tex)) {
                dibujar_centrada(peligros[i].tex, peligros[i].pos,
                                 peligros[i].w, peligros[i].h, false, WHITE);
            } else {
                DrawCircleV(peligros[i].pos, peligros[i].radio,
                            (Color){ 200, 45, 45, 255 });
                DrawCircleLines((int)peligros[i].pos.x, (int)peligros[i].pos.y,
                                (int)peligros[i].radio, MAROON);
            }
        }

        bool enReaccion = (reaccionTimer > 0.0f) && IsTextureValid(texJugadorReaccion);
        Texture2D texActiva = enReaccion ? texJugadorReaccion : texJugador;
        float wActiva = enReaccion ? reacW : jugW;
        float hActiva = enReaccion ? reacH : jugH;

        bool parpadea = (invulnerableTimer > 0.0f) &&
                        (((int)(invulnerableTimer * 12)) % 2 == 0);
        if (!parpadea) {
            dibujar_sombra(pos, wActiva * 0.36f, hActiva * 0.36f);

            if (IsTextureValid(texActiva)) {
                Color tinte = WHITE;
                if (atravesarTimer > 0.0f)      tinte = (Color){ 170, 240, 255, 215 };
                else if (velocidadTimer > 0.0f) tinte = (Color){ 255, 245, 180, 255 };

                dibujar_centrada(texActiva, pos, wActiva, hActiva, mirandoIzq, tinte);
            } else {
                DrawCircleV(pos, 48, BLUE);
            }
        }

        /* HUD superior */
        DrawRectangle(0, 0, W, 78, (Color){ 32, 22, 48, 240 });
        DrawLine(0, 78, W, 78, (Color){ 80, 60, 110, 255 });

        char hud[240];
        int minReq = NIVELES[nivelActual].cablesMinimos;

        sprintf(hud, "Cables: %d / %d", cablesNivel, minReq);
        DrawText(hud, 18, 12, 22, (cablesNivel >= minReq) ? GREEN : GOLD);

        sprintf(hud, "Total: %d", cablesTotales);
        DrawText(hud, 175, 12, 22, WHITE);

        sprintf(hud, "Vidas: %d / %d", vidas, VIDAS_MAX);
        DrawText(hud, 280, 12, 22, (vidas == 1) ? RED : WHITE);

        sprintf(hud, "Nivel %d/%d", nivelActual + 1, MAX_NIVELES);
        DrawText(hud, 410, 12, 22, NEON_PINK);

        sprintf(hud, "%s (min %d)", NIVELES[nivelActual].nombre, minReq);
        DrawText(hud, 520, 14, 18, (Color){ 220, 205, 245, 255 });

        sprintf(hud, "Tiempo: %.1f s", tiempoRestante);
        DrawText(hud, 18, 44, 20,
                 (tiempoRestante <= 10.0f) ? YELLOW : SKYBLUE);

        if (atravesarTimer > 0.0f) {
            sprintf(hud, "Atravesar: %.1fs", atravesarTimer);
            DrawText(hud, 190, 46, 16, SKYBLUE);
        }
        if (velocidadTimer > 0.0f) {
            sprintf(hud, "Velocidad: %.1fs", velocidadTimer);
            DrawText(hud, 350, 46, 16, YELLOW);
        }

        DrawText("WASD: mover | R: reiniciar | ESC/M: menu",
                 520, 54, 14, LIGHTGRAY);

        /* Botón MENU */
        DrawRectangleRec(BTN_MENU, hoverMenu ? (Color){ 115, 175, 245, 255 }
                                             : (Color){ 58, 40, 92, 255 });
        DrawRectangleLinesEx(BTN_MENU, 2, hoverMenu ? GOLD : SKYBLUE);
        const char *txtMenu = "< MENU (M)";
        DrawText(txtMenu,
                 (int)(BTN_MENU.x + (BTN_MENU.width - MeasureText(txtMenu, 16)) / 2),
                 (int)BTN_MENU.y + 5, 16, hoverMenu ? DARKBLUE : WHITE);

        /* ---------- Pantalla: Nivel completado ---------- */
        if (estado == NIVEL_COMPLETADO) {
            DrawRectangle(0, 0, W, H, (Color){ 0, 0, 0, 155 });
            DrawRectangle(110, 170, 780, 300, (Color){ 235, 240, 255, 255 });
            DrawRectangleLinesEx((Rectangle){ 110, 170, 780, 300 }, 4, DARKBLUE);

            char titulo[80];
            sprintf(titulo, "¡NIVEL %d COMPLETADO!", nivelActual + 1);
            int tw = MeasureText(titulo, 38);
            DrawText(titulo, (W - tw) / 2, 200, 38, DARKBLUE);

            sprintf(hud, "Cables en este nivel: %d (mínimo %d)",
                    cablesNivel, NIVELES[nivelActual].cablesMinimos);
            int tw2 = MeasureText(hud, 24);
            DrawText(hud, (W - tw2) / 2, 260, 24, DARKGREEN);

            sprintf(hud, "Total acumulado: %d", cablesTotales);
            int tw3 = MeasureText(hud, 22);
            DrawText(hud, (W - tw3) / 2, 300, 22, DARKGRAY);

            const NivelConfig *sig = &NIVELES[nivelActual + 1];
            sprintf(hud, "Siguiente: Nivel %d — %s (mínimo %d)",
                    nivelActual + 2, sig->nombre, sig->cablesMinimos);
            int tw4 = MeasureText(hud, 20);
            DrawText(hud, (W - tw4) / 2, 345, 20, DARKGRAY);

            const char *ayuda = "ENTER / ESPACIO / R: pasar al siguiente nivel   |   M: menu";
            int tw5 = MeasureText(ayuda, 19);
            DrawText(ayuda, (W - tw5) / 2, 415, 19, DARKGRAY);

        /* ---------- Pantalla: Ganaste todo + PREMIO ---------- */
        } else if (estado == GANADO) {
            DrawRectangle(0, 0, W, H, (Color){ 0, 0, 0, 160 });
            DrawRectangle(110, 150, 780, 380, (Color){ 225, 250, 225, 255 });
            DrawRectangleLinesEx((Rectangle){ 110, 150, 780, 380 }, 4, DARKGREEN);

            const char *titulo = "¡APROBASTE LA CLASE DE OSORIO!";
            int tw = MeasureText(titulo, 36);
            DrawText(titulo, (W - tw) / 2, 180, 36, DARKGREEN);

            sprintf(hud, "Total de jumpers robados: %d", cablesTotales);
            int tw2 = MeasureText(hud, 28);
            DrawText(hud, (W - tw2) / 2, 245, 28, DARKGRAY);

            const char *premio = premio_por_cables(cablesTotales);
            sprintf(hud, "Premio: %s", premio);
            int tw3 = MeasureText(hud, 30);
            DrawText(hud, (W - tw3) / 2, 305, 30, MAROON);

            DrawRectangle(250, 360, 500, 70, (Color){ 255, 255, 255, 200 });
            DrawRectangleLinesEx((Rectangle){ 250, 360, 500, 70 }, 3, GOLD);
            const char *msg = "El laboratorio te reconoce por tu botín de cables.";
            int tw4 = MeasureText(msg, 20);
            DrawText(msg, (W - tw4) / 2, 383, 20, DARKBLUE);

            const char *ayuda = "ENTER o R: jugar de nuevo   |   M: menu";
            int tw5 = MeasureText(ayuda, 20);
            DrawText(ayuda, (W - tw5) / 2, 480, 20, DARKGRAY);

        /* ---------- Pantalla: Perdiste ---------- */
        } else if (estado == PERDIDO) {
            DrawRectangle(0, 0, W, H, (Color){ 0, 0, 0, 155 });
            DrawRectangle(110, 170, 780, 300, (Color){ 255, 225, 235, 255 });
            DrawRectangleLinesEx((Rectangle){ 110, 170, 780, 300 }, 4, MAROON);

            if (perdidoPorMinimo) {
                const char *titulo = "¡TE GANARON LOS JUMPERS!";
                int tw = MeasureText(titulo, 38);
                DrawText(titulo, (W - tw) / 2, 200, 38, RED);

                sprintf(hud, "Reprobaste: necesitabas %d cables y conseguiste %d",
                        NIVELES[nivelActual].cablesMinimos, cablesNivel);
                int tw2 = MeasureText(hud, 22);
                DrawText(hud, (W - tw2) / 2, 260, 22, DARKGRAY);

                sprintf(hud, "Total acumulado: %d", cablesTotales);
                int tw3 = MeasureText(hud, 22);
                DrawText(hud, (W - tw3) / 2, 302, 22, DARKGRAY);

                const char *ayuda = "ENTER o R: reintentar   |   M: menu";
                int tw4 = MeasureText(ayuda, 20);
                DrawText(ayuda, (W - tw4) / 2, 385, 20, DARKGRAY);
            } else {
                const char *titulo = "¡TE ATRAPARON EN CLASE!";
                int tw = MeasureText(titulo, 38);
                DrawText(titulo, (W - tw) / 2, 200, 38, RED);

                sprintf(hud, "Te quedaste sin vidas en el Nivel %d", nivelActual + 1);
                int tw2 = MeasureText(hud, 24);
                DrawText(hud, (W - tw2) / 2, 265, 24, DARKGRAY);

                sprintf(hud, "Cables en este nivel: %d / %d",
                        cablesNivel, NIVELES[nivelActual].cablesMinimos);
                int tw3 = MeasureText(hud, 22);
                DrawText(hud, (W - tw3) / 2, 310, 22, DARKGRAY);

                const char *ayuda = "ENTER o R: reintentar   |   M: menu";
                int tw4 = MeasureText(ayuda, 20);
                DrawText(ayuda, (W - tw4) / 2, 385, 20, DARKGRAY);
            }
        }

        EndDrawing();
    }

    StopMusicStream(musicaFondo);
    UnloadMusicStream(musicaFondo);

    UnloadTexture(texJugador);
    UnloadTexture(texJugadorReaccion);
    UnloadTexture(texCable);
    UnloadTexture(texPeligro1);
    UnloadTexture(texPeligro2);
    UnloadTexture(texPeligro3);
    UnloadTexture(texPowerUp1);
    UnloadTexture(texPowerUp2);

    for (int i = 0; i < MAX_OBSTACULOS; i++)
        UnloadTexture(texEscombros[i]);

    UnloadSound(sndCoin);
    UnloadSound(sndFail);
    UnloadSound(sndPisada);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}