#pragma once

#include <cstdbool>

// =========================
//  Estado general del juego
// =========================

enum class GameMode {
    MENU_MAIN,       // Menú principal
    MENU_DIFFICULTY, // Menú de elección de dificultad
    PLAYING,         // Jugando en el laberinto
    CONTROLS,         // Pantalla de controles
    MENU_PAUSE
};

extern GameMode gGameMode;

extern int menuMainSelected;       // 0: Iniciar, 1: Controles, 2: Salir
extern int menuDifficultySelected; // 0: Fácil, 1: Difícil, 2: Depresión Crónica

// =========================
//  Estado de cámara/jugador
// =========================

extern float camX;
extern float camY;
extern float camZ;

extern float yaw;
extern float pitch;

// Parámetros de movimiento / físicas
extern float baseSpeed;
extern float mouseSens;
extern float gravity;
extern float jumpVel;
extern float velY;
extern bool  onGround;

// Teclas pulsadas (tabla ASCII)
extern bool keys[256];

// Ratón capturado en el centro de la ventana
extern bool mouseCaptured;

// =========================
//  Ventana / fullscreen
// =========================

extern int  winW;
extern int  winH;
extern bool isFullscreen;

// =========================
//  Sprint (doble toque W)
// =========================

extern bool sprint;
extern bool wIsDown;
extern int  lastWTapMs;

constexpr int   SPRINT_DOUBLE_TAP_MS = 250;
constexpr float SPRINT_MULT = 1.8f;

enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};
extern Difficulty gDifficulty;

void setDifficulty(Difficulty d);

void initGL();

// Callback de reshape de GLUT
void reshape(int w, int h);

void setCamera();

void update(int ms);

void display();

void toggleFullscreen();
