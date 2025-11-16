#include "Game.h"
#include "World.h"
#include "Render.h"

#include <GL/glut.h>
#include <GL/glu.h>
#include <cmath>

// =========================
//  Estado global de juego
// =========================

GameMode gGameMode = GameMode::MENU_MAIN;
Difficulty gDifficulty = Difficulty::EASY;

int menuMainSelected = 0;
int menuDifficultySelected = 0;


float camX = 1.5f;
float camY = 1.62f;
float camZ = 1.5f;

float yaw = 0.0f;
float pitch = 0.0f;

float baseSpeed = 4.0f;
float mouseSens = 0.0028f;
float gravity = 18.0f;
float jumpVel = 6.8f;
float velY = 0.0f;
bool  onGround = true;

bool keys[256] = { false };
bool mouseCaptured = false;   // en los menús NO capturamos el ratón

int  winW = 1600;
int  winH = 900;
bool isFullscreen = false;

bool sprint = false;
bool wIsDown = false;
int  lastWTapMs = -100000;

// =========================
//  Inicialización
// =========================

void initGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDepthMask(GL_TRUE);

    // Iluminación global
    GLfloat globalAmbient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    // Luz principal
    GLfloat lightAmbient[] = { 0.9f, 0.9f, 0.9f, 1.0f };
    GLfloat lightDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat lightSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

    GLfloat lightPos[] = { 0.0f, 10.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Material neutro
    GLfloat matAmbient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat matDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat matSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, 0.0f);

    glClearColor(0.07f, 0.07f, 0.10f, 1.0f);

    // Texturas
    initTextures();

    // parámetros del sky
    skyFlipV = true;
    skyYawDeg = 90.0f;
    skyPitchDeg = 270.0f;
    skyRollDeg = 90.0f;

    setDifficulty(Difficulty::EASY);

    // Posición inicial jugador
    PLAYER_SPAWN_X = START_CX();
    PLAYER_SPAWN_Z = START_CZ() + 0.25f * START_D;

    camX = PLAYER_SPAWN_X;
    camZ = PLAYER_SPAWN_Z;
    camY = PLAYER_Y_EYE;

    // Empezamos mostrando el menú principal: cursor visible
    mouseCaptured = false;
    glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
}

void reshape(int w, int h) {
    if (h == 0) h = 1;

    winW = w;
    winH = h;

    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70.0, static_cast<double>(w) / static_cast<double>(h),
        0.05, 400.0);

    glMatrixMode(GL_MODELVIEW);
}

// =========================
//  Cámara
// =========================

void setCamera() {
    float cosP = std::cos(pitch);
    float sinP = std::sin(pitch);
    float cosY = std::cos(yaw);
    float sinY = std::sin(yaw);

    float dirX = cosP * cosY;
    float dirY = sinP;
    float dirZ = cosP * sinY;

    glLoadIdentity();
    gluLookAt(camX, camY, camZ,
        camX + dirX, camY + dirY, camZ + dirZ,
        0, 1, 0);

    GLfloat lightPos[] = { 0.0f, 10.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
}

// =========================
//  Update
// =========================

void update(int ms) {
    // En menús / pantalla de controles: no calculamos físicas
    if (gGameMode != GameMode::PLAYING) {
        glutPostRedisplay();
        glutTimerFunc(16, update, 16);
        return;
    }

    float dt = ms / 1000.0f;

    // Sólo sprint si W está mantenida
    if (!(keys['w'] || keys['W']))
        sprint = false;

    float speed = baseSpeed * (sprint ? SPRINT_MULT : 1.0f);

    float fwdX = std::cos(yaw);
    float fwdZ = std::sin(yaw);
    float rightX = -std::sin(yaw);
    float rightZ = std::cos(yaw);

    float ax = 0.0f;
    float az = 0.0f;

    if (keys['w'] || keys['W']) { ax += fwdX;   az += fwdZ; }
    if (keys['s'] || keys['S']) { ax -= fwdX;   az -= fwdZ; }
    if (keys['d'] || keys['D']) { ax += rightX; az += rightZ; }
    if (keys['a'] || keys['A']) { ax -= rightX; az -= rightZ; }

    float len = std::sqrt(ax * ax + az * az);
    if (len > 0.0001f) {
        ax /= len;
        az /= len;
    }

    const float radius = 0.30f;
    const float eyeH = PLAYER_Y_EYE;
    const float bodyH = 1.80f;

    float nx = camX + ax * speed * dt;
    float nz = camZ + az * speed * dt;

    if (!collideXZ(nx, camZ, radius)) camX = nx;
    if (!collideXZ(camX, nz, radius)) camZ = nz;

    // gravedad / salto
    velY -= gravity * dt;
    float ny = camY + velY * dt;

    if (ny < eyeH) {
        ny = eyeH;
        velY = 0.0f;
        onGround = true;
    }
    else {
        onGround = false;
    }

    if (!collideY(camX, ny - eyeH, camZ, radius, bodyH))
        camY = ny;

    glutPostRedisplay();
    glutTimerFunc(16, update, 16);
}

// =========================
//  Display
// =========================

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    switch (gGameMode) {

    case GameMode::MENU_MAIN:
        // Menú de inicio (fondo imagen, MAZE CODING, etc.)
        glDisable(GL_DEPTH_TEST);
        drawMainMenu();
        break;

    case GameMode::MENU_DIFFICULTY:
        glDisable(GL_DEPTH_TEST);
        drawDifficultyMenu();
        break;

    case GameMode::CONTROLS:
        glDisable(GL_DEPTH_TEST);
        drawControlsScreen();
        break;

    case GameMode::PLAYING:
    case GameMode::MENU_PAUSE:
        // ⬇️ SIEMPRE dibujar el mundo 3D aquí
        glEnable(GL_DEPTH_TEST);

        setCamera();
        drawSkyEquirect(SKYDOME_RAD);
        drawMaze();

        if (gGameMode == GameMode::PLAYING) {
            // Sólo mira cuando jugamos
            drawCircleReticle(10.0f, 48);
        }
        else {
            // Menú de pausa encima del laberinto
            drawPauseMenuOverlay();
        }
        break;
    }

    glutSwapBuffers();
}


// =========================
//  Fullscreen
// =========================

void toggleFullscreen() {
    if (!isFullscreen) {
        isFullscreen = true;
        glutFullScreen();
    }
    else {
        isFullscreen = false;
        int screenW = glutGet(GLUT_SCREEN_WIDTH);
        int screenH = glutGet(GLUT_SCREEN_HEIGHT);
        glutReshapeWindow(winW, winH);
        glutPositionWindow((screenW - winW) / 2, (screenH - winH) / 2);
    }
}

void setDifficulty(Difficulty d) {
    gDifficulty = d;

    // 2) Reconstruir la geometría del mundo en base al nuevo maze
    clearWorldData();           // limpia walls, rects, etc.

    loadMazeForDifficulty(d);
    greedyMerge();
    buildFoyerAndCorridor();
    buildEndRoom();

    // 3) Cambiar texturas según dificultad
    setTexturesForDifficulty(d);  // la definiremos en Render.cpp

    // 4) Reposicionar jugador en el spawn estándar
    PLAYER_SPAWN_X = START_CX();
    PLAYER_SPAWN_Z = START_CZ() + 0.25f * START_D;
    camX = PLAYER_SPAWN_X;
    camZ = PLAYER_SPAWN_Z;
    camY = PLAYER_Y_EYE;
}
