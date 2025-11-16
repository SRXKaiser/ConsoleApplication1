#pragma once

#include <vector>
#include "Game.h"  

struct AABB {
    float minx, miny, minz;
    float maxx, maxy, maxz;
};

struct Rect {
    int x;
    int z;
    int w;
    int l;
};

struct CellCoord {
    int x; // columna  (0 .. gMapW-1)
    int z; // fila     (0 .. gMapH-1)
};

constexpr float CELL = 2.8f;
constexpr float wallH = 3.2f;

// Cada dificultad usa dimensiones ACTIVAS diferentes.
constexpr int MAP_W_MAX = 17;   
constexpr int MAP_H_MAX = 35;


// Dimensiones activas del laberinto cargado actualmente
extern int gMapW;
extern int gMapH;


constexpr float START_W = 6.0f * CELL;
constexpr float START_D = 4.0f * CELL;
constexpr float CORRIDOR_W = 1.5f * CELL;

inline float ENTRANCE_CX() { return ((gMapW / 2) + 0.5f) * CELL; }
inline float START_CX() { return ENTRANCE_CX(); }
inline float START_CZ() { return -8.0f * CELL; }

constexpr float PLAYER_Y_EYE = 1.62f;

extern float PLAYER_SPAWN_X;
extern float PLAYER_SPAWN_Z;

extern int maze[MAP_H_MAX][MAP_W_MAX];

extern std::vector<AABB> walls;

extern std::vector<AABB> extraWalls;
extern std::vector<AABB> decorWalls;
extern std::vector<AABB> hiddenWalls;

extern std::vector<Rect> wallRects;

extern std::vector<CellCoord> greenPrisms;

void greedyMerge();

void buildFoyerAndCorridor();

void buildEndRoom();

bool collideXZ(float nx, float nz, float radius);

bool collideY(float x, float y, float z, float radius, float height);

void loadMazeForDifficulty(Difficulty d);

void clearWorldData();

