#include "Input.h"
#include "Game.h"
#include "World.h"

#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
// =========================
//  Helpers para menú con mouse
// =========================

static int hitMenuList(
    int mouseX, int mouseY,
    int numOptions,
    float startX, float startY,
    float stepY,
    float buttonWidth, float buttonHeight)
{
    // Convertir y de coordenada ventana (0 arriba) a coords ortho (0 abajo)
    float yGL = (float)(winH - mouseY);
    float xGL = (float)mouseX;

    float currentY = startY;

    for (int i = 0; i < numOptions; ++i) {
        float x0 = startX;
        float x1 = startX + buttonWidth;
        float y0 = currentY - (buttonHeight / 2.0f);
        float y1 = currentY + (buttonHeight / 2.0f);

        if (xGL >= x0 && xGL <= x1 && yGL >= y0 && yGL <= y1)
            return i;

        currentY -= stepY * 1.5f;
    }

    return -1;
}
static int hitPauseMenuOption(int mouseX, int mouseY) {
    float buttonWidth = 250.0f;
    float buttonHeight = 70.0f;
    float buttonsStartX = winW * 0.5f - buttonWidth * 0.5f;
    float buttonsStartY = winH * 0.5f + 30.0f;
    float stepY = 100.0f;

    return hitMenuList(mouseX, mouseY, 3,
        buttonsStartX, buttonsStartY,
        stepY, buttonWidth, buttonHeight);
}


static int hitMainMenuOption(int mouseX, int mouseY) {
    float buttonsStartX = winW * 0.7f;
    float buttonsStartY = winH * 0.75f;
    float stepY = 100.0f;
    float buttonWidth = 250.0f;
    float buttonHeight = 70.0f;

    return hitMenuList(mouseX, mouseY, 3,
        buttonsStartX, buttonsStartY,
        stepY, buttonWidth, buttonHeight);
}

static int hitDifficultyOption(int mouseX, int mouseY) {
    float buttonsStartX = winW * 0.7f;
    float buttonsStartY = winH * 0.75f;
    float stepY = 100.0f;
    float buttonWidth = 250.0f;
    float buttonHeight = 70.0f;

    return hitMenuList(mouseX, mouseY, 3,
        buttonsStartX, buttonsStartY,
        stepY, buttonWidth, buttonHeight);
}

// Helpers de hit-test para botones en 2D
static bool hitButton(float mx, float my,
    float cx, float cy, float w, float h)
{
    float x0 = cx - w * 0.5f;
    float x1 = cx + w * 0.5f;
    float y0 = cy - h * 0.5f;
    float y1 = cy + h * 0.5f;
    return (mx >= x0 && mx <= x1 && my >= y0 && my <= y1);
}

void keyboardDown(unsigned char k, int, int) {

    // =====================================
    //  ESC: comportamientos según el modo
    // =====================================
    if (k == 27) { // ESC

        if (gGameMode == GameMode::PLAYING) {
            // PAUSAR el juego → ir al menú de pausa
            gGameMode = GameMode::MENU_PAUSE;
            mouseCaptured = false;
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
            return;
        }

        if (gGameMode == GameMode::MENU_PAUSE) {
            // ESC en pausa -> reanudar rápido
            gGameMode = GameMode::PLAYING;
            mouseCaptured = true;
            glutSetCursor(GLUT_CURSOR_NONE);
            glutWarpPointer(winW / 2, winH / 2);
            return;
        }

        if (gGameMode == GameMode::CONTROLS) {
            // Desde la pantalla de controles, volver al menú de inicio
            gGameMode = GameMode::MENU_MAIN;
            return;
        }

        if (gGameMode == GameMode::MENU_DIFFICULTY) {
            // Desde el menú de dificultad, volver al menú principal
            gGameMode = GameMode::MENU_MAIN;
            return;
        }

        if (gGameMode == GameMode::MENU_MAIN) {
            // ESC en el menú principal de inicio cierra el juego
            std::exit(0);
        }
    }

    // En la pantalla de controles no queremos manejar otras teclas
    if (gGameMode == GameMode::CONTROLS)
        return;

    // =====================================
    //  Menú principal (inicio) o pausa
    // =====================================
    if (gGameMode == GameMode::MENU_MAIN || gGameMode == GameMode::MENU_PAUSE) {

        if (k == 13) { // ENTER
            switch (menuMainSelected) {
            case 0: // INICIAR o REANUDAR
                if (gGameMode == GameMode::MENU_MAIN) {
                    // INICIAR → ir al menú de dificultad
                    gGameMode = GameMode::MENU_DIFFICULTY;
                    menuDifficultySelected = 0;
                }
                else {
                    // MENU_PAUSE → REANUDAR
                    gGameMode = GameMode::PLAYING;
                    mouseCaptured = true;
                    glutSetCursor(GLUT_CURSOR_NONE);
                    glutWarpPointer(winW / 2, winH / 2);
                }
                return;

            case 1: // CONTROLES
                gGameMode = GameMode::CONTROLS;
                return;

            case 2: // SALIR
                if (gGameMode == GameMode::MENU_MAIN) {
                    // En el menú inicial: salir del juego
                    std::exit(0);
                }
                else {
                    // En pausa: volver al menú principal de inicio
                    gGameMode = GameMode::MENU_MAIN;
                    mouseCaptured = false;
                    glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
                }
                return;
            }
        }

        return;
    }

    // =====================================
    //  Menú de dificultad (solo ENTER)
    // =====================================
    if (gGameMode == GameMode::MENU_DIFFICULTY) {

        if (k == 13) { // ENTER
            switch (menuDifficultySelected) {
            case 0:
                setDifficulty(Difficulty::EASY);
                break;
            case 1:
                setDifficulty(Difficulty::MEDIUM);
                break;
            case 2:
                setDifficulty(Difficulty::HARD);
                break;
            }

            gGameMode = GameMode::PLAYING;

            // Capturar ratón al entrar al juego
            mouseCaptured = true;
            glutSetCursor(GLUT_CURSOR_NONE);
            glutWarpPointer(winW / 2, winH / 2);
        }

        return;
    }

    // =====================================
    //  Si no estamos jugando, ignorar resto
    // =====================================
    if (gGameMode != GameMode::PLAYING)
        return;

    // =====================================
    //  MODO JUGANDO (FPS)
    // =====================================
    keys[k] = true;

    // Sprint por doble toque de W
    if (k == 'w' || k == 'W') {
        int now = glutGet(GLUT_ELAPSED_TIME);
        if (!wIsDown) {
            if (now - lastWTapMs <= SPRINT_DOUBLE_TAP_MS)
                sprint = true;

            lastWTapMs = now;
            wIsDown = true;
        }
    }

    // Saltar
    if (k == ' ' && onGround) {
        velY = jumpVel;
        onGround = false;
    }
}




void keyboardUp(unsigned char k, int, int) {
    if (gGameMode != GameMode::PLAYING)
        return;

    keys[k] = false;

    if ((k == 'w') || (k == 'W')) {
        wIsDown = false;
        sprint = false;
    }
}


// Para evitar recursión infinita al hacer warp del ratón
static bool ignoreWarp = false;

void passiveMotion(int x, int y) {
    // ==============================
    // 1) Cámara en modo PLAYING
    // ==============================
    if (gGameMode == GameMode::PLAYING && mouseCaptured) {

        // Evento artificial generado por glutWarpPointer: lo ignoramos
        if (ignoreWarp) {
            ignoreWarp = false;
            return;
        }

        int cx = winW / 2;
        int cy = winH / 2;

        int dx = x - cx;
        int dy = y - cy;

        // Movimiento de cámara
        yaw += dx * mouseSens;
        pitch -= dy * mouseSens;

        const float PITCH_MAX = 89.0f;
        if (pitch > PITCH_MAX) pitch = PITCH_MAX;
        if (pitch < -PITCH_MAX) pitch = -PITCH_MAX;

        // Recentrar el ratón
        ignoreWarp = true;
        glutWarpPointer(cx, cy);

        glutPostRedisplay();
        return;
    }

    // =================================
    // 2) Hover en menús con ratón libre
    // =================================
    if (!mouseCaptured) {

        // Menú de inicio → hover con ratón
        if (gGameMode == GameMode::MENU_MAIN) {
            int hit = hitMainMenuOption(x, y);   // helper que ya tienes
            if (hit >= 0 && hit < 3) {
                menuMainSelected = hit;
                glutPostRedisplay();
            }
            return;
        }

        // Menú de pausa: solo teclado, sin ratón
        if (gGameMode == GameMode::MENU_PAUSE) {
            return;
        }

        // Menú de dificultad → hover con ratón
        if (gGameMode == GameMode::MENU_DIFFICULTY) {
            int hit = hitDifficultyOption(x, y); // helper que ya tienes
            if (hit >= 0 && hit < 3) {
                menuDifficultySelected = hit;
                glutPostRedisplay();
            }
            return;
        }

        // CONTROLS u otros: no hacemos nada
        return;
    }

    // Si el ratón está capturado pero NO estamos en PLAYING, no hacemos nada
}



void mouseButton(int button, int state, int x, int y) {

    // Ignorar soltado del botón izquierdo
    if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
        return;
    }

    // =====================================================
    // 1) ALT + clic izq. en juego → capturar/liberar ratón
    // =====================================================
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN &&
        gGameMode == GameMode::PLAYING)
    {
        int modifiers = glutGetModifiers();
        if (modifiers & GLUT_ACTIVE_ALT) {
            mouseCaptured = !mouseCaptured;
            if (mouseCaptured) {
                glutSetCursor(GLUT_CURSOR_NONE);
                ignoreWarp = true;
                glutWarpPointer(winW / 2, winH / 2);
            }
            else {
                glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
            }
            return;
        }
    }

    // ===========================================
    // 2) Menú de inicio: clic en los tres botones
    // ===========================================
    if (gGameMode == GameMode::MENU_MAIN &&
        button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        int hit = hitMainMenuOption(x, y);
        if (hit < 0 || hit >= 3)
            return;

        menuMainSelected = hit; // para que coincida con teclado

        switch (hit) {
        case 0: // INICIAR
            gGameMode = GameMode::MENU_DIFFICULTY;
            menuDifficultySelected = 0;
            break;

        case 1: // CONTROLES
            gGameMode = GameMode::CONTROLS;
            break;

        case 2: // SALIR
            std::exit(0);
            break;
        }

        glutPostRedisplay();
        return;
    }

    // ===========================================
    // 3) Menú de dificultad: clic en la dificultad
    // ===========================================
    if (gGameMode == GameMode::MENU_DIFFICULTY &&
        button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        int hit = hitDifficultyOption(x, y);
        if (hit < 0 || hit >= 3)
            return;

        menuDifficultySelected = hit;

        // Igual que ENTER en el menú de dificultad
        switch (hit) {
        case 0:
            setDifficulty(Difficulty::EASY);
            break;
        case 1:
            setDifficulty(Difficulty::MEDIUM);
            break;
        case 2:
            setDifficulty(Difficulty::HARD);
            break;
        }

        gGameMode = GameMode::PLAYING;

        // Capturar ratón al entrar al juego
        mouseCaptured = true;
        glutSetCursor(GLUT_CURSOR_NONE);
        ignoreWarp = true;
        glutWarpPointer(winW / 2, winH / 2);

        glutPostRedisplay();
        return;
    }

    // ============================
    // 4) Menú de pausa: sin ratón
    // ============================
    if (gGameMode == GameMode::MENU_PAUSE) {
        // Solo teclado (flechas + ENTER), así que ignoramos el ratón
        return;
    }

    // Otros modos (CONTROLS, etc.) tampoco usan ratón aquí.
}

void specialKeys(int key, int x, int y) {

    // F11: fullscreen toggle (si lo tenías)
    if (key == GLUT_KEY_F11) {
        toggleFullscreen();
        return;
    }

    // En CONTROLS no tiene sentido mover selección
    if (gGameMode == GameMode::CONTROLS)
        return;

    // Menú principal o pausa → usamos las mismas opciones
    if (gGameMode == GameMode::MENU_MAIN || gGameMode == GameMode::MENU_PAUSE) {

        int numOptions = 3; // INICIAR/REANUDAR, CONTROLES, SALIR

        if (key == GLUT_KEY_UP) {
            menuMainSelected = (menuMainSelected - 1 + numOptions) % numOptions;
        }
        else if (key == GLUT_KEY_DOWN) {
            menuMainSelected = (menuMainSelected + 1) % numOptions;
        }

        glutPostRedisplay();
        return;
    }

    if (gGameMode == GameMode::MENU_DIFFICULTY) {

        int numOptions = 3; // Facil / Dificil / Depresion Cronica

        if (key == GLUT_KEY_UP) {
            menuDifficultySelected = (menuDifficultySelected - 1 + numOptions) % numOptions;
        }
        else if (key == GLUT_KEY_DOWN) {
            menuDifficultySelected = (menuDifficultySelected + 1) % numOptions;
        }

        glutPostRedisplay();
        return;
    }

}
