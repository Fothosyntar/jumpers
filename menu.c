#include "raylib.h"
#include "menu.h.c"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Colores extra */
#define CYAN (Color){ 0, 240, 255, 255 }
#define NEON_PINK (Color){ 255, 70, 160, 255 }
#define PANEL_OSCURO (Color){ 34, 20, 56, 240 }

int nivelInicialSeleccionado = 1;
Estadisticas g_estadisticas = { 0 };

/* ============================================================
 *  RÉCORDS Y LOGROS (records.txt)
 * ============================================================ */

void cargar_estadisticas(void)
{
    FILE *f = fopen("records.txt", "r");
    if (!f) return;

    Estadisticas e = { 0 };
    char key[32];
    int val;

    while (fscanf(f, "%31s", key) == 1) {
        if (strcmp(key, "partidas") == 0 && fscanf(f, "%d", &val) == 1) {
            e.partidas = val;
        } else if (strcmp(key, "victorias") == 0 && fscanf(f, "%d", &val) == 1) {
            e.victorias = val;
        } else if (strcmp(key, "derrotas_tiempo") == 0 && fscanf(f, "%d", &val) == 1) {
            e.derrotasTiempo = val;
        } else if (strcmp(key, "derrotas_vidas") == 0 && fscanf(f, "%d", &val) == 1) {
            e.derrotasVidas = val;
        } else if (strcmp(key, "mejor_total") == 0 && fscanf(f, "%d", &val) == 1) {
            e.mejorTotalCables = val;
        } else if (strcmp(key, "mejor_nivel") == 0 && fscanf(f, "%d", &val) == 1) {
            e.mejorNivel = val;
        } else if (strcmp(key, "logro") == 0) {
            int idx, flag;
            if (fscanf(f, "%d %d", &idx, &flag) == 2 &&
                idx >= 0 && idx < NUM_LOGROS) {
                e.logros[idx] = flag ? 1 : 0;
            }
        } else {
            char rest[128];
            fgets(rest, sizeof(rest), f);
        }
    }

    fclose(f);
    g_estadisticas = e;
}

void guardar_estadisticas(void)
{
    FILE *f = fopen("records.txt", "w");
    if (!f) return;

    fprintf(f, "partidas %d\n", g_estadisticas.partidas);
    fprintf(f, "victorias %d\n", g_estadisticas.victorias);
    fprintf(f, "derrotas_tiempo %d\n", g_estadisticas.derrotasTiempo);
    fprintf(f, "derrotas_vidas %d\n", g_estadisticas.derrotasVidas);
    fprintf(f, "mejor_total %d\n", g_estadisticas.mejorTotalCables);
    fprintf(f, "mejor_nivel %d\n", g_estadisticas.mejorNivel);

    for (int i = 0; i < NUM_LOGROS; i++)
        fprintf(f, "logro %d %d\n", i, g_estadisticas.logros[i]);

    fclose(f);
}

void registrar_logro(int idx)
{
    if (idx < 0 || idx >= NUM_LOGROS) return;
    if (!g_estadisticas.logros[idx]) {
        g_estadisticas.logros[idx] = 1;
        guardar_estadisticas();
    }
}

static const char *NOMBRES_LOGROS[NUM_LOGROS] = {
    "Primer cable robado",
    "Nivel 1 aprobado",
    "Nivel 2 aprobado",
    "Aprobaste la clase",
    "Rata de laboratorio (20 cables)",
    "Leyenda (35 cables al ganar)",
    "Intacto (ganar sin recibir dano)",
    "Manos rapidas (ambos power-ups)"
};

/* ============================================================
 *  AUDIO 8-BIT (ESC y botones)
 * ============================================================ */

static Sound generar_beep_8bit(float frec, float dur, float vol)
{
    const int sr = 44100;
    int total = (int)(sr * dur);
    short *data = (short *)malloc((size_t)total * sizeof(short));

    for (int i = 0; i < total; i++) {
        float t = (float)i / sr;
        float sq = (sinf(2.0f * PI * frec * t) >= 0.0f) ? 1.0f : -1.0f;
        float env = 1.0f;
        int fade = sr / 200;
        if (i < fade) env = (float)i / fade;
        else if (i > total - fade) env = (float)(total - i) / fade;
        data[i] = (short)(sq * vol * env * 16000.0f);
    }

    Wave w = { 0 };
    w.frameCount = (unsigned int)total;
    w.sampleRate = (unsigned int)sr;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = data;

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

static Sound cargar_sonido_esc(void)
{
    Sound s = LoadSound("resources/make_more_sound-8-bit.mp3");
    if (!IsSoundValid(s)) {
        TraceLog(LOG_WARNING, "No se encontro make_more_sound-8-bit.mp3; usando beep 8-bit");
        s = generar_beep_8bit(440.0f, 0.09f, 0.45f);
    } else {
        SetSoundVolume(s, 0.45f);
    }
    return s;
}

static Sound cargar_sonido_teclado(void)
{
    Sound s = LoadSound("resources/teclado.mp3");
    if (!IsSoundValid(s)) {
        s = LoadSound("resources/intro/teclado.mp3");
    }
    if (!IsSoundValid(s)) {
        s = LoadSound("resources/intro/magiaz-teclado-371743.mp3");
    }

    if (IsSoundValid(s)) {
        SetSoundVolume(s, 0.55f);
    } else {
        TraceLog(LOG_WARNING, "No se encontro resources/teclado.mp3");
    }
    return s;
}

/* ============================================================
 *  FONDO, RETRATO Y ADORNOS DE FONDO
 * ============================================================ */

static void menu_dibujar_fondo(int W, int H)
{
    ClearBackground((Color){ 76, 48, 114, 255 });

    for (int x = 0; x < W; x += 64)
        DrawLine(x, 0, x, H, (Color){ 64, 40, 98, 255 });
    for (int y = 0; y < H; y += 64)
        DrawLine(0, y, W, y, (Color){ 64, 40, 98, 255 });
}

static void dibujar_retrato(Texture2D tex, float x, float y, float size,
                            float slideOffset, float bob, Color bordeColor)
{
    DrawRectangle((int)(x + 6), (int)(y + 6), (int)size, (int)size,
                  (Color){ 18, 8, 32, 190 });

    DrawRectangle((int)x, (int)y, (int)size, (int)size,
                  (Color){ 28, 16, 46, 255 });

    if (IsTextureValid(tex)) {
        float lado = (float)((tex.width < tex.height) ? tex.width : tex.height);
        float cropX = ((float)tex.width  - lado) / 2.0f;
        float cropY = ((float)tex.height - lado) / 2.0f;

        Rectangle src = { cropX, cropY, lado, lado };
        Rectangle dst = { x + slideOffset, y + bob, size, size };

        DrawTexturePro(tex, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);

        for (int sy = 0; sy < (int)size; sy += 6) {
            DrawLine((int)(x + slideOffset), (int)(y + bob + sy),
                     (int)(x + slideOffset + size), (int)(y + bob + sy),
                     (Color){ 0, 0, 0, 30 });
        }
    }

    DrawRectangleLinesEx((Rectangle){ x + slideOffset, y + bob, size, size },
                         4, bordeColor);
    DrawRectangleLinesEx((Rectangle){ x + slideOffset - 5, y + bob - 5,
                                      size + 10, size + 10 },
                         2, GOLD);

    int cx = (int)(x + slideOffset);
    int cy = (int)(y + bob);
    int s = (int)size;
    DrawRectangle(cx - 8, cy - 8, 18, 5, NEON_PINK);
    DrawRectangle(cx - 8, cy - 8, 5, 18, NEON_PINK);
    DrawRectangle(cx + s - 10, cy + s + 3, 18, 5, CYAN);
    DrawRectangle(cx + s + 3, cy + s - 10, 5, 18, CYAN);
}

/* Dibuja una textura de adorno centrada en (cx, cy) manteniendo proporción */
static void dibujar_adorno_slot(Texture2D activo, float cx, float cy,
                                float maxW, float maxH, float bob,
                                float rot, unsigned char alpha)
{
    if (!IsTextureValid(activo)) return;

    float sx = maxW / (float)activo.width;
    float sy = maxH / (float)activo.height;
    float esc = (sx < sy) ? sx : sy;

    float dw = (float)activo.width  * esc;
    float dh = (float)activo.height * esc;

    Rectangle src = { 0, 0, (float)activo.width, (float)activo.height };
    Rectangle dst = { cx, cy + bob, dw, dh };
    Vector2 origen = { dw / 2.0f, dh / 2.0f };

    Color tinte = { 255, 255, 255, alpha };

    DrawTexturePro(activo, src, dst, origen, rot, tinte);
}

/* Adornos animados cubriendo las zonas vacías del fondo (debajo de los botones) */
static void dibujar_adornos_fondo(Texture2D adorno1, Texture2D adorno2, int W, int H)
{
    if (!IsTextureValid(adorno1) && !IsTextureValid(adorno2)) return;

    double t = GetTime();

    /* Zonas vacías del fondo (coinciden con las marcadas en rojo + esquina inferior derecha) */
    typedef struct {
        float rx, ry;      /* posición relativa 0..1 dentro de la ventana */
        float maxW, maxH;
        float bobAmp;
        float rotAmp;
    } Slot;

    const Slot slots[] = {
        /* Izquierda medio (círculo rojo izquierdo) */
        { 0.135f, 0.500f, 240.0f, 180.0f, 5.0f, 0.045f },
        /* Abajo izquierda (círculo rojo inferior izquierdo) */
        { 0.165f, 0.780f, 230.0f, 175.0f, 5.0f, 0.045f },
        /* Arriba derecha (círculo rojo superior derecho) */
        { 0.860f, 0.240f, 235.0f, 175.0f, 5.0f, 0.045f },
        /* Abajo derecha (donde estaba el adorno) */
        { 0.855f, 0.790f, 255.0f, 185.0f, 5.0f, 0.045f },
        /* Centro-derecha extra para rellenar fondo */
        { 0.865f, 0.520f, 200.0f, 150.0f, 4.0f, 0.035f },
        /* Arriba izquierda extra para equilibrar */
        { 0.140f, 0.220f, 190.0f, 145.0f, 4.0f, 0.035f }
    };

    int nSlots = (int)(sizeof(slots) / sizeof(slots[0]));

    for (int i = 0; i < nSlots; i++) {
        /* Alternancia de fotogramas desfasada por slot para efecto de oleada */
        int frame = ((int)(t * 4.0f) + i) % 2;
        Texture2D activo = (frame == 0) ? adorno1 : adorno2;
        if (!IsTextureValid(activo)) activo = adorno1;
        if (!IsTextureValid(activo)) activo = adorno2;

        float cx = slots[i].rx * (float)W;
        float cy = slots[i].ry * (float)H;

        float bob = sinf((float)t * 2.6f + i * 1.1f) * slots[i].bobAmp;
        float rot = sinf((float)t * 1.8f + i * 0.7f) * slots[i].rotAmp;

        /* Ligeramente translúcido para que se lea como fondo */
        dibujar_adorno_slot(activo, cx, cy,
                            slots[i].maxW, slots[i].maxH,
                            bob, rot, 215);
    }
}

/* ============================================================
 *  ENVOLTURA DE TEXTO (FUENTE PIXEL)
 * ============================================================ */

static int envolver_texto_pixel(const char *texto, float fontSize, float spacing,
                                float anchoMax, char lineas[][160], int maxLineas)
{
    Font pixel = GetFontDefault();
    char copia[1400];
    strncpy(copia, texto, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    int n = 0;
    char *parrafo = strtok(copia, "\n");

    while (parrafo && n < maxLineas) {
        char *palabra = strtok(parrafo, " ");
        char actual[160] = "";

        while (palabra && n < maxLineas) {
            char prueba[160];
            if (actual[0] == '\0')
                snprintf(prueba, sizeof(prueba), "%s", palabra);
            else
                snprintf(prueba, sizeof(prueba), "%s %s", actual, palabra);

            if (MeasureTextEx(pixel, prueba, fontSize, spacing).x <= anchoMax) {
                strncpy(actual, prueba, sizeof(actual) - 1);
                actual[sizeof(actual) - 1] = '\0';
            } else {
                if (actual[0] != '\0') {
                    strncpy(lineas[n], actual, 159);
                    lineas[n][159] = '\0';
                    n++;
                }
                strncpy(actual, palabra, sizeof(actual) - 1);
                actual[sizeof(actual) - 1] = '\0';
            }
            palabra = strtok(NULL, " ");
        }

        if (actual[0] != '\0' && n < maxLineas) {
            strncpy(lineas[n], actual, 159);
            lineas[n][159] = '\0';
            n++;
        }

        parrafo = strtok(NULL, "\n");
        if (parrafo && n < maxLineas) {
            lineas[n][0] = '\0';
            n++;
        }
    }

    return n;
}

/* ============================================================
 *  HISTORIA
 * ============================================================ */

static const char *DIALOGOS[] = {
    "Crm, suena el timbre. En la clase de Osorio los recursos son compartidos y escasos. El destino de tu circuito depende de dos reglas:",

    "1) Devolver la Caja B del grupo al almacén con todos sus componentes. Es compartida: sin caja no hay práctica ni nota.",

    "2) Acaparar la mayor cantidad de jumpers antes de que tus compañeros se queden con los buenos cables. Cada cable cuenta.",

    "Esto es la supervivencia en Electrónica Digital: todos pelean por los recursos del laboratorio antes de que acabe la clase.",

    "Quien pierde, termina pelando cables hembra-hembra y rezando para que no hagan falso. Quien vence... simplemente conecta."
};
#define NUM_DIALOGOS ((int)(sizeof(DIALOGOS) / sizeof(DIALOGOS[0])))

static void cambiar_ventana(int w, int h)
{
    SetWindowSize(w, h);
    int m = GetCurrentMonitor();
    SetWindowPosition((GetMonitorWidth(m) - w) / 2, (GetMonitorHeight(m) - h) / 2);
}

#define INTRO_ALTO 300

static void ejecutar_intro(int W, int H, Texture2D tex1, Texture2D tex2, Sound sndEsc)
{
    Font pixel = GetFontDefault();

    int pagina = 0;
    float visibleChars = 0.0f;
    float slideAnim = 0.0f;
    float tiempoTotal = 0.0f;
    float tiempoTeclado = 0.0f;

    Sound sndTeclado = cargar_sonido_teclado();

    const float lado = (float)(H - 110);
    const float px = 28.0f, py = 26.0f;

    Rectangle caja = { px + lado + 40.0f, 18.0f, 0.0f, 0.0f };
    caja.width  = (float)W - caja.x - 24.0f;
    caja.height = (float)H - 30.0f - caja.y - 16.0f;

    const float fontSize   = 32.0f;
    const float spacing    = 1.0f;
    const float lineHeight = 34.0f;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        tiempoTotal += dt;

        if (tiempoTeclado > 0.0f) {
            tiempoTeclado -= dt;
            if (tiempoTeclado <= 0.0f && IsSoundValid(sndTeclado) && IsSoundPlaying(sndTeclado)) {
                StopSound(sndTeclado);
            }
        }

        if (slideAnim < 1.0f) {
            slideAnim += dt * 4.5f;
            if (slideAnim > 1.0f) slideAnim = 1.0f;
        }

        char lineas[10][160];
        int nLineas = envolver_texto_pixel(DIALOGOS[pagina], fontSize, spacing,
                                           caja.width - 44.0f, lineas, 10);

        int totalChars = 0;
        for (int i = 0; i < nLineas; i++)
            totalChars += (int)strlen(lineas[i]);
        if (totalChars <= 0) totalChars = 1;

        visibleChars += dt * 60.0f;
        if (visibleChars > (float)totalChars) visibleChars = (float)totalChars;
        bool completo = ((int)visibleChars >= totalChars);

        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySound(sndEsc);
            if (IsSoundValid(sndTeclado)) {
                StopSound(sndTeclado);
                UnloadSound(sndTeclado);
            }
            return;
        }

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

            if (IsSoundValid(sndTeclado)) {
                StopSound(sndTeclado);
                PlaySound(sndTeclado);
                tiempoTeclado = 2.0f;
            }

            if (!completo) {
                visibleChars = (float)totalChars;
            } else {
                pagina++;
                if (pagina >= NUM_DIALOGOS) {
                    PlaySound(sndEsc);
                    if (IsSoundValid(sndTeclado)) {
                        StopSound(sndTeclado);
                        UnloadSound(sndTeclado);
                    }
                    return;
                }
                visibleChars = 0.0f;
                slideAnim = 0.0f;
            }
        }

        BeginDrawing();
        menu_dibujar_fondo(W, H);

        float ease = 1.0f - powf(1.0f - slideAnim, 3.0f);
        float slideOffset = -170.0f * (1.0f - ease);
        float bob = sinf(tiempoTotal * 4.0f) * 3.0f;

        int parpadeo = completo ? 0 : ((int)(tiempoTotal * 8.0f)) % 2;
        Texture2D iconoActivo = (parpadeo == 0) ? tex1 : tex2;
        if (!IsTextureValid(iconoActivo)) iconoActivo = tex1;

        dibujar_retrato(iconoActivo, px, py, lado, slideOffset, bob, NEON_PINK);

        int yNombre = (int)(py + lado + 14);
        DrawText("CRM.exe", (int)px, yNombre, 20, GOLD);
        DrawText("EN LINEA", (int)px + MeasureText("CRM.exe", 20) + 12,
                 yNombre + 4, 14, CYAN);

        DrawRectangle((int)caja.x + 6, (int)caja.y + 6,
                      (int)caja.width, (int)caja.height,
                      (Color){ 15, 8, 28, 200 });
        DrawRectangleRec(caja, PANEL_OSCURO);
        DrawRectangleLinesEx(caja, 4, GOLD);
        DrawRectangleLinesEx((Rectangle){ caja.x - 5, caja.y - 5,
                                          caja.width + 10, caja.height + 10 },
                             2, NEON_PINK);

        char pagTxt[32];
        sprintf(pagTxt, "%d / %d", pagina + 1, NUM_DIALOGOS);
        DrawText(pagTxt, (int)(caja.x + caja.width) - MeasureText(pagTxt, 16) - 14,
                 (int)caja.y + 10, 16, (Color){ 160, 130, 220, 180 });

        int charsRestantes = (int)visibleChars;
        float yTexto = caja.y + 26.0f;
        float xTexto = caja.x + 22.0f;

        for (int i = 0; i < nLineas; i++) {
            if (lineas[i][0] == '\0') {
                yTexto += 18.0f;
                continue;
            }

            int lenLinea = (int)strlen(lineas[i]);
            int aDibujar = charsRestantes;
            if (aDibujar > lenLinea) aDibujar = lenLinea;
            if (aDibujar < 0) aDibujar = 0;

            while (aDibujar > 0 && aDibujar < lenLinea &&
                   ((unsigned char)lineas[i][aDibujar] & 0xC0) == 0x80) {
                aDibujar--;
            }

            if (aDibujar > 0) {
                char sub[160];
                memcpy(sub, lineas[i], (size_t)aDibujar);
                sub[aDibujar] = '\0';

                DrawTextEx(pixel, sub,
                           (Vector2){ xTexto + 2.0f, yTexto + 2.0f },
                           fontSize, spacing, (Color){ 12, 6, 22, 190 });
                DrawTextEx(pixel, sub,
                           (Vector2){ xTexto, yTexto },
                           fontSize, spacing, WHITE);
            }

            charsRestantes -= aDibujar;
            if (charsRestantes < 0) charsRestantes = 0;
            yTexto += lineHeight;
        }

        if (completo) {
            bool blink = (((int)(tiempoTotal * 2.5f)) % 2 == 0);
            if (blink) {
                const char *sig = (pagina == NUM_DIALOGOS - 1)
                    ? ">> ENTER / CLIC PARA ABRIR EL MENU"
                    : ">> ENTER / CLIC PARA CONTINUAR";
                DrawText(sig, (int)(caja.x + caja.width) - MeasureText(sig, 16) - 14,
                         (int)(caja.y + caja.height) - 26, 16, GOLD);
            }
        }

        DrawRectangle(0, H - 30, W, 30, (Color){ 26, 14, 44, 240 });
        DrawLine(0, H - 30, W, H - 30, MAGENTA);
        DrawText("ENTER / ESPACIO / CLIC: avanzar   |   ESC: saltar historia",
                 22, H - 22, 14, LIGHTGRAY);

        EndDrawing();
    }

    if (IsSoundValid(sndTeclado)) {
        StopSound(sndTeclado);
        UnloadSound(sndTeclado);
    }
}

/* ============================================================
 *  MENÚ PRINCIPAL
 * ============================================================ */

static void dibujar_boton_estilo(Rectangle r, const char *etiqueta,
                                 const char *prefijo, bool hover, Color colorBorde)
{
    DrawRectangle((int)r.x + 5, (int)r.y + 5, (int)r.width, (int)r.height,
                  (Color){ 15, 8, 28, 180 });

    DrawRectangleRec(r, hover ? (Color){ 115, 175, 245, 255 }
                              : (Color){ 58, 40, 92, 255 });
    DrawRectangleLinesEx(r, 3, hover ? GOLD : colorBorde);

    int tamPrefijo = 20;
    int tamTexto = 24;
    int anchoPref = MeasureText(prefijo, tamPrefijo);
    int anchoTxt = MeasureText(etiqueta, tamTexto);
    int total = anchoPref + 12 + anchoTxt;

    int xInicio = (int)r.x + ((int)r.width - total) / 2;
    int yPref = (int)r.y + 20;
    int yTxt = (int)r.y + 16;

    DrawText(prefijo, xInicio, yPref, tamPrefijo, hover ? DARKBLUE : CYAN);
    DrawText(etiqueta, xInicio + anchoPref + 12, yTxt, tamTexto,
             hover ? DARKBLUE : WHITE);
}

static int menu_principal(int conIntro)
{
    const int W = GetScreenWidth();
    const int H = GetScreenHeight();

    SetExitKey(KEY_NULL);
    cargar_estadisticas();

    Texture2D tex1 = LoadTexture("resources/intro/led1.jpg");
    Texture2D tex2 = LoadTexture("resources/intro/led2.jpg");

    /* Adornos animados del menú */
    Texture2D adorno1 = LoadTexture("resources/adorno_menu_animado_1.png");
    if (!IsTextureValid(adorno1))
        adorno1 = LoadTexture("resources/intro/adorno_menu_animado_1.png");

    Texture2D adorno2 = LoadTexture("resources/adorno_menu_animado_2.png");
    if (!IsTextureValid(adorno2))
        adorno2 = LoadTexture("resources/intro/adorno_menu_animado_2.png");

    if (!IsTextureValid(tex1)) TraceLog(LOG_WARNING, "Falta resources/intro/led1.jpg");
    if (!IsTextureValid(tex2)) TraceLog(LOG_WARNING, "Falta resources/intro/led2.jpg");
    if (!IsTextureValid(adorno1)) TraceLog(LOG_WARNING, "Falta resources/adorno_menu_animado_1.png");
    if (!IsTextureValid(adorno2)) TraceLog(LOG_WARNING, "Falta resources/adorno_menu_animado_2.png");

    Sound sndEsc = cargar_sonido_esc();

    int fase = conIntro ? 0 : 1;
    int resultado = 0;
    bool mostrarStats = false;

    if (!conIntro) {
        BeginDrawing();
        menu_dibujar_fondo(W, H);
        EndDrawing();
    }

    while (!WindowShouldClose())
    {
        if (fase == 0) {
            cambiar_ventana(W, INTRO_ALTO);
            ejecutar_intro(W, INTRO_ALTO, tex1, tex2, sndEsc);
            if (WindowShouldClose()) break;

            cambiar_ventana(W, H);

            BeginDrawing();
            menu_dibujar_fondo(W, H);
            EndDrawing();

            fase = 1;
            continue;
        }

        Vector2 mouse = GetMousePosition();
        bool clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        /* ---------------- Pantalla de ESTADISTICAS ---------------- */
        if (mostrarStats) {
            Rectangle btnVolver = { (float)(W - 280) / 2.0f, 535.0f, 280.0f, 52.0f };
            bool hoverVolver = CheckCollisionPointRec(mouse, btnVolver);

            if ((clic && hoverVolver) || IsKeyPressed(KEY_ESCAPE) ||
                IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                PlaySound(sndEsc);
                mostrarStats = false;
                continue;
            }

            BeginDrawing();
            menu_dibujar_fondo(W, H);
            dibujar_adornos_fondo(adorno1, adorno2, W, H); /* Adornos de fondo */

            Rectangle panel = { 70.0f, 50.0f, (float)W - 140.0f, 570.0f };
            DrawRectangle((int)panel.x + 6, (int)panel.y + 6,
                          (int)panel.width, (int)panel.height,
                          (Color){ 15, 8, 28, 200 });
            DrawRectangleRec(panel, PANEL_OSCURO);
            DrawRectangleLinesEx(panel, 4, GOLD);
            DrawRectangleLinesEx((Rectangle){ panel.x - 5, panel.y - 5,
                                              panel.width + 10, panel.height + 10 },
                                 2, NEON_PINK);

            const char *titulo = "ESTADISTICAS Y LOGROS";
            int wTit = MeasureText(titulo, 36);
            DrawText(titulo, (W - wTit) / 2, 75, 36, GOLD);

            char buf[160];
            int y = 120;

            sprintf(buf, "Partidas jugadas: %d", g_estadisticas.partidas);
            DrawText(buf, 100, y, 22, WHITE); y += 30;

            sprintf(buf, "Victorias (clase aprobada): %d", g_estadisticas.victorias);
            DrawText(buf, 100, y, 22, (Color){ 150, 255, 190, 255 }); y += 30;

            sprintf(buf, "Derrotas por tiempo: %d", g_estadisticas.derrotasTiempo);
            DrawText(buf, 100, y, 22, WHITE); y += 30;

            sprintf(buf, "Derrotas por vidas: %d", g_estadisticas.derrotasVidas);
            DrawText(buf, 100, y, 22, WHITE); y += 30;

            sprintf(buf, "Mejor total de jumpers: %d", g_estadisticas.mejorTotalCables);
            DrawText(buf, 100, y, 22, GOLD); y += 30;

            sprintf(buf, "Mejor nivel aprobado: %d / 3", g_estadisticas.mejorNivel);
            DrawText(buf, 100, y, 22, GOLD);

            DrawText("LOGROS:", 100, 300, 24, CYAN);

            for (int i = 0; i < NUM_LOGROS; i++) {
                int col = (i < 4) ? 0 : 1;
                int row = i % 4;
                int x = (col == 0) ? 100 : 520;
                int ly = 332 + row * 30;

                Rectangle cb = { (float)x, (float)(ly + 2), 18.0f, 18.0f };
                DrawRectangleLinesEx(cb, 2, GOLD);

                bool desbloqueado = (g_estadisticas.logros[i] != 0);
                if (desbloqueado) {
                    DrawRectangle((int)cb.x + 4, (int)cb.y + 4, 10, 10, GREEN);
                }

                DrawText(NOMBRES_LOGROS[i], x + 28, ly, 18,
                         desbloqueado ? WHITE : (Color){ 140, 125, 170, 200 });
            }

            DrawRectangleRec(btnVolver, hoverVolver ? (Color){ 115, 175, 245, 255 }
                                                    : (Color){ 58, 40, 92, 255 });
            DrawRectangleLinesEx(btnVolver, 3, hoverVolver ? GOLD : CYAN);
            const char *txtVolver = "VOLVER";
            int wVol = MeasureText(txtVolver, 24);
            DrawText(txtVolver,
                     (int)(btnVolver.x + (btnVolver.width - wVol) / 2.0f),
                     (int)btnVolver.y + 14, 24,
                     hoverVolver ? DARKBLUE : WHITE);

            EndDrawing();
            continue;
        }

        /* ---------------- MENÚ PRINCIPAL ---------------- */
        const int yTitulo = 40;
        const int ySub    = 96;
        const int yLabelNivel = 138;

        const float nW = 165.0f, nH = 52.0f, nGap = 20.0f;
        float nX = (float)(W - (3 * nW + 2 * nGap)) / 2.0f;
        float nY = (float)yLabelNivel + 32.0f;

        Rectangle btnNivel[3] = {
            { nX,                         nY, nW, nH },
            { nX + (nW + nGap),           nY, nW, nH },
            { nX + 2.0f * (nW + nGap),    nY, nW, nH }
        };

        float xBtn = (float)(W - 380) / 2.0f;
        float yBtn = nY + nH + 26.0f;

        Rectangle btnJugar    = { xBtn, yBtn,             380, 64 };
        Rectangle btnHistoria = { xBtn, yBtn + 80.0f,     380, 56 };
        Rectangle btnStats    = { xBtn, yBtn + 144.0f,    380, 56 };
        Rectangle btnSalir    = { xBtn, yBtn + 208.0f,    380, 56 };

        if (IsKeyPressed(KEY_ONE))   nivelInicialSeleccionado = 1;
        if (IsKeyPressed(KEY_TWO))   nivelInicialSeleccionado = 2;
        if (IsKeyPressed(KEY_THREE)) nivelInicialSeleccionado = 3;

        for (int i = 0; i < 3; i++) {
            if (clic && CheckCollisionPointRec(mouse, btnNivel[i])) {
                PlaySound(sndEsc);
                nivelInicialSeleccionado = i + 1;
            }
        }

        bool hoverJugar    = CheckCollisionPointRec(mouse, btnJugar);
        bool hoverHistoria = CheckCollisionPointRec(mouse, btnHistoria);
        bool hoverStats    = CheckCollisionPointRec(mouse, btnStats);
        bool hoverSalir    = CheckCollisionPointRec(mouse, btnSalir);

        if ((clic && hoverJugar) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            PlaySound(sndEsc);
            resultado = 1;
            break;
        }
        if (clic && hoverHistoria) {
            PlaySound(sndEsc);
            fase = 0;
            continue;
        }
        if (clic && hoverStats) {
            PlaySound(sndEsc);
            mostrarStats = true;
            continue;
        }
        if ((clic && hoverSalir) || IsKeyPressed(KEY_ESCAPE)) {
            PlaySound(sndEsc);
            break;
        }

        BeginDrawing();
        menu_dibujar_fondo(W, H);

        /* Adornos animados como FONDO (encima del morado, debajo de textos y botones) */
        dibujar_adornos_fondo(adorno1, adorno2, W, H);

        const char *titulo = "ROBO DE CABLES JUMPERS";
        int wTit = MeasureText(titulo, 48);
        DrawText(titulo, (W - wTit) / 2 + 3, yTitulo + 3, 48, BLACK);
        DrawText(titulo, (W - wTit) / 2, yTitulo, 48, GOLD);

        const char *sub = "CLASE DE OSORIO // SUPERVIVENCIA EN EL LABORATORIO";
        int wSub = MeasureText(sub, 20);
        DrawText(sub, (W - wSub) / 2, ySub, 20,
                 (Color){ 220, 205, 245, 255 });

        const char *lblNivel = "ELIGE NIVEL (1 / 2 / 3):";
        int wLbl = MeasureText(lblNivel, 20);
        DrawText(lblNivel, (W - wLbl) / 2, yLabelNivel, 20, CYAN);

        for (int i = 0; i < 3; i++) {
            bool sel = (nivelInicialSeleccionado == i + 1);
            bool hov = CheckCollisionPointRec(mouse, btnNivel[i]);

            DrawRectangle((int)btnNivel[i].x + 4, (int)btnNivel[i].y + 4,
                          (int)btnNivel[i].width, (int)btnNivel[i].height,
                          (Color){ 15, 8, 28, 170 });

            Color fondo = sel ? (Color){ 115, 175, 245, 255 }
                              : (hov ? (Color){ 78, 58, 122, 255 }
                                     : (Color){ 50, 34, 80, 255 });
            Color borde = sel ? GOLD : (hov ? CYAN : (Color){ 135, 110, 185, 200 });

            DrawRectangleRec(btnNivel[i], fondo);
            DrawRectangleLinesEx(btnNivel[i], sel ? 3 : 2, borde);

            char txt[32];
            sprintf(txt, "NIVEL %d", i + 1);
            int tw = MeasureText(txt, 24);
            DrawText(txt,
                     (int)(btnNivel[i].x + (btnNivel[i].width - tw) / 2.0f),
                     (int)btnNivel[i].y + 14,
                     24, sel ? DARKBLUE : WHITE);
        }

        char txtJugar[48];
        sprintf(txtJugar, "JUGAR (NIVEL %d)", nivelInicialSeleccionado);

        dibujar_boton_estilo(btnJugar,    txtJugar,       ">", hoverJugar,    CYAN);
        dibujar_boton_estilo(btnHistoria, "VER HISTORIA", "?", hoverHistoria, GOLD);
        dibujar_boton_estilo(btnStats,    "ESTADISTICAS", "=", hoverStats,    (Color){ 120, 220, 255, 255 });
        dibujar_boton_estilo(btnSalir,    "SALIR",        "X", hoverSalir,    MAROON);

        DrawRectangle(0, H - 52, W, 52, (Color){ 26, 14, 44, 240 });
        DrawLine(0, H - 52, W, H - 52, CYAN);
        DrawText("1 / 2 / 3: elegir nivel   |   ENTER / ESPACIO: jugar   |   ESC: salir",
                 22, H - 34, 18, LIGHTGRAY);

        EndDrawing();
    }

    if (IsSoundValid(sndEsc)) UnloadSound(sndEsc);
    if (IsTextureValid(tex1)) UnloadTexture(tex1);
    if (IsTextureValid(tex2)) UnloadTexture(tex2);
    if (IsTextureValid(adorno1)) UnloadTexture(adorno1);
    if (IsTextureValid(adorno2)) UnloadTexture(adorno2);
    return resultado;
}

int mostrar_intro_y_menu(void)
{
    return menu_principal(1);
}

int mostrar_menu(void)
{
    return menu_principal(0);
}