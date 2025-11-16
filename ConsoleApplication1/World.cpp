#include "World.h"
#include "Game.h"
#include <algorithm>
#include <cstring>
#include <cmath>

float PLAYER_SPAWN_X = 0.0f;
float PLAYER_SPAWN_Z = 0.0f;

int gMapW = 7;
int gMapH = 35;

int maze[MAP_H_MAX][MAP_W_MAX];

std::vector<AABB> decorWalls;
std::vector<AABB> hiddenWalls;
std::vector<AABB> walls;
std::vector<AABB> extraWalls;
std::vector<Rect> wallRects;

std::vector<CellCoord> greenPrisms;

// Matriz del laberinto (tal cual tu código)
static const int mazeEasy[35][7] = {
    {1,1,1,0,1,1,1}, // 0  - entrada centrada
    {1,0,0,0,1,1,1}, // 1
    {1,0,1,1,0,0,1}, // 2
    {1,0,1,0,1,0,1}, // 3
    {1,0,0,0,1,0,1}, // 4
    {1,1,1,0,1,0,1}, // 5
    {1,0,0,0,0,0,1}, // 6
    {1,0,1,1,1,0,1}, // 7
    {1,0,0,0,1,0,1}, // 8
    {1,1,1,0,1,1,1}, // 9
    {1,0,0,0,0,0,1}, // 10
    {1,0,1,0,1,1,1}, // 11
    {1,0,1,0,0,0,1}, // 12
    {1,1,1,0,1,1,1}, // 13
    {1,0,0,0,1,0,1}, // 14
    {1,0,1,1,1,0,1}, // 15
    {1,0,1,0,0,0,1}, // 16
    {1,0,1,0,1,0,1}, // 17
    {1,0,0,0,1,0,1}, // 18
    {1,1,1,1,1,0,1}, // 19
    {1,0,0,0,0,0,1}, // 20
    {1,0,1,1,1,1,1}, // 21
    {1,0,0,0,1,0,1}, // 22
    {1,1,1,0,0,0,1}, // 23
    {1,0,0,0,1,0,1}, // 24
    {1,0,1,1,1,0,1}, // 25
    {1,0,0,0,1,0,1}, // 26
    {1,1,1,0,1,1,1}, // 27
    {1,0,1,0,0,0,1}, // 28
    {1,0,1,0,1,0,1}, // 29
    {1,0,0,0,1,0,1}, // 30
    {1,1,1,1,1,0,1}, // 31
    {1,0,0,0,0,0,1}, // 32
    {1,0,1,0,1,1,1}, // 33
    {1,1,1,0,1,1,1}  // 34
};

// ---------- MEDIUM: 17x35 ----------
// Salida en el centro de la última fila (columna 8, fila 34)

static const int mazeMedium[35][17] = {
    //   0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16   (x)
    /*  0*/ {1,1,1,1,1,1,0,1,0,1, 1, 1, 1, 1, 1, 1,1},
    /*  1*/ {1,0,0,1,0,1,0,1,0,1, 0, 1, 0, 0, 1, 0,1},
    /*  2*/ {1,1,0,1,0,1,0,0,0,1, 0, 1, 1, 0, 1, 0,1},
    /*  3*/ {1,0,0,0,0,1,0,1,0,0, 0, 0, 1, 0, 0, 0,1},
    /*  4*/ {1,0,1,1,0,1,0,1,1,1, 1, 0, 1, 1, 1, 0,1},
    /*  5*/ {1,0,1,0,0,0,0,0,0,1, 0, 0, 0, 0, 1, 0,1},
    /*  6*/ {1,0,1,0,1,1,0,1,0,1, 1, 1, 1, 0, 1, 0,1},
    /*  7*/ {1,0,0,0,1,0,0,1,0,0, 0, 0, 1, 0, 0, 0,1},
    /*  8*/ {1,1,1,0,1,0,0,1,1,1, 1, 0, 1, 1, 1, 0,1},
    /*  9*/ {1,0,0,0,0,0,0,0,0,0, 1, 0, 0, 0, 1, 0,1},
    /* 10*/ {1,0,1,1,1,0,0,0,1,0, 1, 1, 1, 0, 1, 0,1},
    /* 11*/ {1,0,1,0,0,0,0,0,1,0, 0, 0, 1, 0, 0, 0,1},
    /* 12*/ {1,0,1,0,1,1,0,0,1,1, 1, 0, 1, 1, 1, 0,1},
    /* 13*/ {1,0,0,0,1,0,0,0,0,0, 1, 0, 0, 0, 1, 0,1},
    /* 14*/ {1,1,1,0,1,0,0,1,1,0, 1, 0, 1, 0, 1, 0,1},
    /* 15*/ {1,0,0,0,1,0,0,0,0,0, 0, 0, 1, 0, 0, 0,1},
    /* 16*/ {1,0,1,1,1,0,0,0,1,1, 1, 0, 1, 1, 1, 0,1},
    /* 17*/ {1,0,1,0,0,0,0,0,1,0, 0, 0, 1, 0, 0, 0,1},
    /* 18*/ {1,0,1,0,1,1,0,0,1,1, 1, 0, 1, 0, 1, 0,1},
    /* 19*/ {1,0,0,0,1,0,0,0,0,0, 1, 0, 0, 0, 1, 0,1},
    /* 20*/ {1,1,1,0,1,0,0,1,1,0, 1, 0, 1, 1, 1, 0,1},
    /* 21*/ {1,0,0,0,1,0,0,0,0,0, 0, 0, 1, 0, 0, 0,1},
    /* 22*/ {1,0,1,1,1,0,0,0,1,1, 1, 0, 1, 0, 1, 0,1},
    /* 23*/ {1,0,0,0,0,0,0,0,1,0, 0, 0, 1, 0, 0, 0,1},
    /* 24*/ {1,1,1,1,1,0,0,1,1,0, 1, 1, 1, 0, 1, 0,1},
    /* 25*/ {1,0,0,0,1,0,0,0,1,0, 1, 0, 0, 0, 1, 0,1},
    /* 26*/ {1,0,1,0,1,1,0,0,1,1, 1, 0, 1, 0, 1, 0,1},
    /* 27*/ {1,0,1,0,0,0,0,0,0,0, 0, 0, 1, 0, 0, 0,1},
    /* 28*/ {1,0,1,1,1,0,0,1,1,1, 1, 1, 1, 0, 1, 0,1},
    /* 29*/ {1,0,0,0,1,0,0,0,1,0, 0, 0, 0, 0, 1, 0,1},
    /* 30*/ {1,1,1,0,1,1,0,0,1,1, 1, 1, 1, 0, 1, 0,1},
    /* 31*/ {1,0,0,0,0,0,0,0,0,0, 0, 0, 1, 0, 0, 0,1},
    /* 32*/ {1,0,1,1,1,0,0,1,1,1, 1, 0, 1, 1, 1, 0,1},
    /* 33*/ {1,0,0,0,0,0,0,0,0,0, 0, 0, 0, 0, 0, 0,1},
    /* 34*/ {1,1,1,1,1,1,1,1,0,1, 1, 1, 1, 1, 1, 1,1} // salida en (x=9, y=34)
};


static std::vector<CellCoord> greenPrismsEasy = {
    {1,  2},
    {3,  6},
    {5, 10},
    {1, 20},
    {3, 28}
};
static std::vector<CellCoord> greenPrismsMedium = {
    { 8,  1},  // cerca del inicio, pasillo central
    { 3,  5},
    {13,  7},
    { 5, 13},
    {10, 19},
    { 2, 23},
    { 8, 30}   // antes de la zona final
};

static const int (*mazeHard)[17] = mazeMedium;
static std::vector<CellCoord> greenPrismsHard = greenPrismsMedium;


// =========================
//  Helpers internos
// =========================
void clearWorldData() {
    walls.clear();
    extraWalls.clear();
    decorWalls.clear();
    hiddenWalls.clear();
    wallRects.clear();
}
static void copyMazeIntoActive(const int* src, int srcW, int srcH) {
    // Dimensiones activas
    gMapW = srcW;
    gMapH = srcH;

    // Rellenar todo con pared por defecto
    for (int z = 0; z < MAP_H_MAX; ++z) {
        for (int x = 0; x < MAP_W_MAX; ++x) {
            maze[z][x] = 1;
        }
    }

    // Copiar submatriz real
    for (int z = 0; z < srcH; ++z) {
        for (int x = 0; x < srcW; ++x) {
            maze[z][x] = src[z * srcW + x];
        }
    }
}
void loadMazeForDifficulty(Difficulty d) {
    switch (d) {
    case Difficulty::EASY:
        copyMazeIntoActive(&mazeEasy[0][0], 7, 35);
        greenPrisms = greenPrismsEasy;
        break;
    case Difficulty::MEDIUM:
        copyMazeIntoActive(&mazeMedium[0][0], 17, 35);
        greenPrisms = greenPrismsMedium;
        break;
    case Difficulty::HARD:
        copyMazeIntoActive(&mazeMedium[0][0], 15, 30);
        greenPrisms = greenPrismsHard;
        break;
    }
}

static inline float clampf(float v, float a, float b) {
    return v < a ? a : (v > b ? b : v);
}

static inline AABB MakeAABB(float x0, float y0, float z0,
    float x1, float y1, float z1)
{
    AABB b;
    b.minx = std::min(x0, x1); b.maxx = std::max(x0, x1);
    b.miny = std::min(y0, y1); b.maxy = std::max(y0, y1);
    b.minz = std::min(z0, z1); b.maxz = std::max(z0, z1);
    return b;
}

// =========================
//  Construcción del mundo
// =========================

// greedy merge de muros
void greedyMerge() {
    wallRects.clear();
    walls.clear();

    if (gMapW <= 0 || gMapH <= 0) return;

    bool visited[MAP_H_MAX][MAP_W_MAX];
    for (int z = 0; z < MAP_H_MAX; ++z)
        for (int x = 0; x < MAP_W_MAX; ++x)
            visited[z][x] = false;

    for (int z = 0; z < gMapH; ++z) {
        for (int x = 0; x < gMapW; ++x) {
            if (visited[z][x]) continue;
            if (maze[z][x] == 0) continue; // pasillo

            // Expandir en X
            int w = 1;
            while (x + w < gMapW && !visited[z][x + w] && maze[z][x + w] == 1) {
                ++w;
            }

            // Expandir en Z lo máximo posible manteniendo fila de muros
            int l = 1;
            bool done = false;
            while (z + l < gMapH && !done) {
                for (int xx = x; xx < x + w; ++xx) {
                    if (visited[z + l][xx] || maze[z + l][xx] == 0) {
                        done = true;
                        break;
                    }
                }
                if (!done) ++l;
            }

            // Marcar visitadas
            for (int zz = z; zz < z + l; ++zz) {
                for (int xx = x; xx < x + w; ++xx) {
                    visited[zz][xx] = true;
                }
            }

            Rect r;
            r.x = x;
            r.z = z;
            r.w = w;
            r.l = l;
            wallRects.push_back(r);

            // AABB en coordenadas del mundo
            AABB a;
            a.minx = x * CELL;
            a.maxx = (x + w) * CELL;
            a.minz = z * CELL;
            a.maxz = (z + l) * CELL;
            a.miny = 0.0f;
            a.maxy = wallH;
            walls.push_back(a);
        }
    }
}

void buildFoyerAndCorridor() {
    extraWalls.clear();

    const float sx0 = START_CX() - 0.5f * START_W;
    const float sx1 = START_CX() + 0.5f * START_W;
    const float sz0 = START_CZ() - 0.5f * START_D;
    const float sz1 = START_CZ() + 0.5f * START_D;

    const float corridorHalf = 0.5f * CORRIDOR_W;
    const float cx0 = START_CX() - corridorHalf;
    const float cx1 = START_CX() + corridorHalf;
    const float cz0 = sz1;
    const float cz1 = 0.0f;

    const float eps = 0.05f;

    // cinco muros del foyer
    extraWalls.emplace_back(MakeAABB(sx0, 0.0f, sz1 - eps, cx0, wallH, sz1 + eps));
    extraWalls.emplace_back(MakeAABB(cx1, 0.0f, sz1 - eps, sx1, wallH, sz1 + eps));
    extraWalls.emplace_back(MakeAABB(sx0 - eps, 0.0f, sz0, sx0 + eps, wallH, sz1));
    extraWalls.emplace_back(MakeAABB(sx1 - eps, 0.0f, sz0, sx1 + eps, wallH, sz1));
    extraWalls.emplace_back(MakeAABB(sx0, 0.0f, sz0 - eps, sx1, wallH, sz0 + eps));

    // paredes del pasillo
    extraWalls.emplace_back(MakeAABB(cx0 - eps, 0.0f, cz0, cx0 + eps, wallH, cz1));
    extraWalls.emplace_back(MakeAABB(cx1 - eps, 0.0f, cz0, cx1 + eps, wallH, cz1));

    walls.insert(walls.end(), extraWalls.begin(), extraWalls.end());
}

void buildEndRoom() {
    const float centerX = ENTRANCE_CX();
    const float labEndZ = MAP_H_MAX * CELL;

    const float roomW = 4.0f * CELL;
    const float roomD = 3.0f * CELL;
    const float halfW = 0.5f * roomW;

    const float rx0 = centerX - halfW;
    const float rx1 = centerX + halfW;
    const float rz0 = labEndZ;
    const float rz1 = labEndZ + roomD;

    const float doorW = CORRIDOR_W + 0.5f * CELL;
    const float halfDoor = 0.5f * doorW;
    const float doorX0 = centerX - halfDoor;
    const float doorX1 = centerX + halfDoor;

    const float jambThk = 0.12f * CELL;
    const float eps = 0.05f;

    auto addWall = [&](float x0, float y0, float z0,
        float x1, float y1, float z1)
        {
            AABB a = MakeAABB(x0, y0, z0, x1, y1, z1);
            walls.emplace_back(a);
            extraWalls.emplace_back(a);
        };

    // jambas puerta
    addWall(doorX0 - jambThk, 0.0f, rz0 - eps, doorX0, wallH, rz0 + eps);
    addWall(doorX1, 0.0f, rz0 - eps, doorX1 + jambThk, wallH, rz0 + eps);

    // laterales y fondo
    addWall(rx0 - eps, 0.0f, rz0, rx0 + eps, wallH, rz1); // lateral izq
    addWall(rx1 - eps, 0.0f, rz0, rx1 + eps, wallH, rz1); // lateral der
    addWall(rx0, 0.0f, rz1 - eps, rx1, wallH, rz1 + eps); // fondo
}
static bool collideXZWithAABB(float x, float z, float radius, const AABB& b) {
    // Expandimos el AABB en XZ por el radio
    float minx = b.minx - radius;
    float maxx = b.maxx + radius;
    float minz = b.minz - radius;
    float maxz = b.maxz + radius;

    return (x >= minx && x <= maxx && z >= minz && z <= maxz);
}

// Colisión volumétrica en Y para cilindro (x,y,z,radius,height) y AABB
static bool collideYWithAABB(float x, float y, float z,
    float radius, float height,
    const AABB& b)
{
    // Primero XZ como arriba
    float minx = b.minx - radius;
    float maxx = b.maxx + radius;
    float minz = b.minz - radius;
    float maxz = b.maxz + radius;
    if (!(x >= minx && x <= maxx && z >= minz && z <= maxz))
        return false;

    float cylBottom = y;
    float cylTop = y + height;

    // Overlap en Y
    if (cylTop <= b.miny)  return false;
    if (cylBottom >= b.maxy) return false;

    return true;
}

// Recorremos todas las paredes que queremos considerar para colisión
static bool collideXZAll(float x, float z, float radius) {
    // Maze principal
    for (const auto& w : walls) {
        if (collideXZWithAABB(x, z, radius, w))
            return true;
    }
    // Extras decorativos que también quieres sólidos:
    for (const auto& w : extraWalls) {
        if (collideXZWithAABB(x, z, radius, w))
            return true;
    }
    for (const auto& w : decorWalls) {
        if (collideXZWithAABB(x, z, radius, w))
            return true;
    }
    for (const auto& w : hiddenWalls) {
        if (collideXZWithAABB(x, z, radius, w))
            return true;
    }

    return false;
}

static bool collideYAll(float x, float y, float z, float radius, float height) {
    for (const auto& w : walls) {
        if (collideYWithAABB(x, y, z, radius, height, w))
            return true;
    }
    for (const auto& w : extraWalls) {
        if (collideYWithAABB(x, y, z, radius, height, w))
            return true;
    }
    for (const auto& w : decorWalls) {
        if (collideYWithAABB(x, y, z, radius, height, w))
            return true;
    }
    for (const auto& w : hiddenWalls) {
        if (collideYWithAABB(x, y, z, radius, height, w))
            return true;
    }

    return false;
}


bool collideXZ(float nx, float nz, float radius) {
    return collideXZAll(nx, nz, radius);
}

bool collideY(float x, float y, float z, float radius, float height) {
    return collideYAll(x, y, z, radius, height);
}