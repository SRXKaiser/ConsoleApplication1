#pragma once

#include <GL/glut.h>
#include "World.h"
#include "Game.h"   // para Difficulty

// =========================
//  Texturas y skydome
// =========================

// Texturas activas
extern GLuint texWall;
extern GLuint texSkyEquirect;

// Texturas por dificultad
extern GLuint texWallEasy;
extern GLuint texWallMedium;
extern GLuint texSkyEquirectEasy;
extern GLuint texSkyEquirectMedium;

// Parámetros del skydome
extern float skyYawDeg;
extern float skyPitchDeg;
extern float skyRollDeg;
extern bool  skyFlipV;

constexpr float SKYDOME_RAD = 250.0f;

// Inicializa/carga las texturas necesarias
void initTextures();

// Cambia las texturas activas según la dificultad
void setTexturesForDifficulty(Difficulty d);

// Dibuja el cielo equirectangular
void drawSkyEquirect(float radius);

// Dibuja TODO el laberinto
void drawMaze();

// Dibuja la retícula circular en el centro de la pantalla
void drawCircleReticle(float radiusPx, int segments);

// =========================
//  Menús 2D
// =========================

// Menú principal: Jugar / Controles / Salir
void drawMainMenu();

// Menú de dificultad: Fácil / Medio / Depresión Crónica
void drawDifficultyMenu();

// Pantalla de controles
void drawControlsScreen();
void drawPauseMenuOverlay();
