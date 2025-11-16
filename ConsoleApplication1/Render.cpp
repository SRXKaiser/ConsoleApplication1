#include "Render.h"
#include "Game.h"

#include <GL/glu.h>
#include <cmath>
#include <iostream>
#include <vector>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =========================
//  Estado de texturas
// =========================

GLuint texWall = 0;
GLuint texSkyEquirect = 0;

// Texturas por dificultad
GLuint texWallEasy = 0;
GLuint texWallMedium = 0;
GLuint texSkyEquirectEasy = 0;
GLuint texSkyEquirectMedium = 0;

// Sky orientation
float skyYawDeg = 0.0f;
float skyPitchDeg = 0.0f;
float skyRollDeg = 0.0f;
bool  skyFlipV = true;

// Menú MAZE CODING
GLuint texMenuBackground = 0;
static const char* menuBackgroundImage = "textures/fondo__menu.jpg";

std::vector<std::string> mainMenuOptions = {
    "INICIAR",
    "CONTROLES",
    "SALIR"
};

std::vector<std::string> startSubmenuOptions = {
    "Facil",
    "Dificil",
    "Depresion Cronica"
};

std::vector<std::string> controlsText = {
    "W - Avanzar",
    "A - Izquierda",
    "S - Retroceder",
    "D - Derecha",
    "Mouse - Camara",
    "Espacio - Saltar"
};

static const float UV_SCALE = 0.25f;

// =========================
//  Helpers generales
// =========================

static inline float clampf(float v, float a, float b) {
    return v < a ? a : (v > b ? b : v);
}

static GLuint loadTextureSTB(const char* filename) {
    int w, h, ch;

    // GUI / muros: queremos que se vean "derechos" (flip vertical)
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(filename, &w, &h, &ch, 3);
    if (!data) {
        std::cerr << "Error cargando textura: " << filename << std::endl;
        return 0;
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);

    return id;
}

static GLuint loadTextureEquirect(const char* filename) {
    int w, h, ch;

    // Panorama: NO queremos flip; ya lo estamos corrigiendo con skyFlipV
    stbi_set_flip_vertically_on_load(false);

    unsigned char* data = stbi_load(filename, &w, &h, &ch, 3);
    if (!data) {
        std::cerr << "Error cargando panorama: " << filename << std::endl;
        return 0;
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);

    return id;
}


// =========================
//  Helpers de texto / 2D
// =========================

static int getBitmapHeight(void* font) {
    if (font == GLUT_BITMAP_TIMES_ROMAN_24) return 24;
    if (font == GLUT_BITMAP_HELVETICA_18)  return 18;
    if (font == GLUT_BITMAP_9_BY_15)       return 15;
    return 18;
}

static int glutBitmapLengthLocal(void* font, const char* str) {
    int length = 0;
    for (const char* p = str; *p; ++p) {
        length += glutBitmapWidth(font, *p);
    }
    return length;
}

static void drawBitmapText(const std::string& text, float x, float y, void* font = GLUT_BITMAP_9_BY_15) {
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(font, c);
    }
}

static void beginMenu2D() {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

static void endMenu2D() {
    glPopMatrix();                 // MODELVIEW
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

static void drawMenuBackground() {
    if (texMenuBackground == 0) return;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texMenuBackground);
    glColor4f(1.f, 1.f, 1.f, 1.f);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(0, 0);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(winW, 0);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(winW, winH);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(0, winH);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

static void drawMenuOptions(const std::vector<std::string>& options,
    int selectedOption,
    float startX, float startY, float stepY)
{
    void* optionFont = GLUT_BITMAP_TIMES_ROMAN_24;
    float currentY = startY;

    float buttonWidth = 250.0f;
    float buttonHeight = 70.0f;

    for (int i = 0; i < (int)options.size(); ++i) {
        const std::string& text = options[i];
        int optionWidth = glutBitmapLengthLocal(optionFont, text.c_str());

        float buttonRectX = startX;
        float buttonRectY = currentY - (buttonHeight / 2.0f);

        glDisable(GL_TEXTURE_2D);

        GLfloat fillColor[4] = { 0.0f, 0.3f, 0.0f, 0.7f };
        GLfloat fillSelected[4] = { 0.1f, 0.7f, 0.1f, 0.9f };
        GLfloat borderColor[4] = { 0.2f, 1.0f, 0.2f, 1.0f };

        float pulse = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.005f) + 1.0f) * 0.5f;

        if (i == selectedOption) {
            borderColor[0] = 0.2f + 0.2f * pulse;
            borderColor[2] = 0.2f + 0.2f * pulse;
        }

        glColor4fv((i == selectedOption) ? fillSelected : fillColor);
        glBegin(GL_QUADS);
        glVertex2f(buttonRectX, buttonRectY);
        glVertex2f(buttonRectX + buttonWidth, buttonRectY);
        glVertex2f(buttonRectX + buttonWidth, buttonRectY + buttonHeight);
        glVertex2f(buttonRectX, buttonRectY + buttonHeight);
        glEnd();

        glLineWidth(4);
        glColor4fv(borderColor);
        glBegin(GL_LINE_LOOP);
        glVertex2f(buttonRectX, buttonRectY);
        glVertex2f(buttonRectX + buttonWidth, buttonRectY);
        glVertex2f(buttonRectX + buttonWidth, buttonRectY + buttonHeight);
        glVertex2f(buttonRectX, buttonRectY + buttonHeight);
        glEnd();

        if (i == selectedOption) {
            glColor4fv(borderColor);
            glBegin(GL_TRIANGLES);
            glVertex2f(buttonRectX - 15, currentY);
            glVertex2f(buttonRectX - 30, currentY - 10);
            glVertex2f(buttonRectX - 30, currentY + 10);
            glEnd();
        }

        glColor3f(1.f, 1.f, 1.f);
        float textX = buttonRectX + (buttonWidth - optionWidth) / 2.0f;
        float textY = currentY - (getBitmapHeight(optionFont) / 2.0f) + 8.0f;
        drawBitmapText(text, textX, textY, optionFont);

        currentY -= stepY * 1.5f;
    }
}

static void drawControlsList(const std::vector<std::string>& controls,
    float startX, float startY, float stepY)
{
    void* font = GLUT_BITMAP_TIMES_ROMAN_24;
    float currentY = startY;

    float pulse = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.005f) + 1.0f) * 0.5f;
    GLfloat neonColor[4] = { 0.2f + 0.2f * pulse, 1.0f,
                              0.2f + 0.2f * pulse, 0.9f + 0.1f * pulse };
    GLfloat whiteColor[4] = { 1.f, 1.f, 1.f, 1.f };

    glDisable(GL_TEXTURE_2D);

    for (const std::string& text : controls) {
        glColor4fv(neonColor);
        drawBitmapText(text, startX - 1, currentY, font);
        drawBitmapText(text, startX + 1, currentY, font);
        drawBitmapText(text, startX, currentY - 1, font);
        drawBitmapText(text, startX, currentY + 1, font);

        glColor4fv(whiteColor);
        drawBitmapText(text, startX, currentY, font);

        currentY -= stepY;
    }

    currentY -= stepY * 1.5f;
    std::string returnText = "Presiona ENTER para volver";

    glColor4fv(neonColor);
    drawBitmapText(returnText, startX - 1, currentY, font);
    drawBitmapText(returnText, startX + 1, currentY, font);
    drawBitmapText(returnText, startX, currentY - 1, font);
    drawBitmapText(returnText, startX, currentY + 1, font);

    glColor4fv(whiteColor);
    drawBitmapText(returnText, startX, currentY, font);

    glEnable(GL_TEXTURE_2D);
}

// =========================
//  Piso y volumen de muros
// =========================

static void drawDarkFloorArea(float x0, float z0, float x1, float z1) {
    const float y = -0.001f; // evita z-fighting

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_LIGHTING_BIT);

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);

    const GLfloat darkADF[] = { 0.10f, 0.10f, 0.10f, 1.0f };
    const GLfloat noSpec[] = { 0.0f,  0.0f,  0.0f,  1.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, darkADF);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, darkADF);
    glMaterialfv(GL_FRONT, GL_SPECULAR, noSpec);
    glMaterialf(GL_FRONT, GL_SHININESS, 0.0f);

    glBegin(GL_QUADS);
    glNormal3f(0.f, 1.f, 0.f);
    glVertex3f(x0, y, z0);
    glVertex3f(x1, y, z0);
    glVertex3f(x1, y, z1);
    glVertex3f(x0, y, z1);
    glEnd();

    const GLfloat white[] = { 1.f, 1.f, 1.f, 1.f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, white);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, white);
    glMaterialfv(GL_FRONT, GL_SPECULAR, noSpec);
    glMaterialf(GL_FRONT, GL_SHININESS, 0.0f);

    glPopAttrib();
}

static void drawEndRoomFloor() {
    const float centerX = ENTRANCE_CX();
    const float labEndZ = gMapH * CELL;
    const float roomW = 4.0f * CELL;
    const float roomD = 3.0f * CELL;
    const float halfW = 0.5f * roomW;

    const float rx0 = centerX - halfW;
    const float rx1 = centerX + halfW;
    const float rz0 = labEndZ;
    const float rz1 = labEndZ + roomD;

    drawDarkFloorArea(rx0, rz0, rx1, rz1);
}

static void drawFoyerCorridorFloors() {
    const float sx0 = START_CX() - 0.5f * START_W;
    const float sx1 = START_CX() + 0.5f * START_W;
    const float sz0 = START_CZ() - 0.5f * START_D;
    const float sz1 = START_CZ() + 0.5f * START_D;

    const float corridorHalf = 0.5f * CORRIDOR_W;
    const float cx0 = START_CX() - corridorHalf;
    const float cx1 = START_CX() + corridorHalf;
    const float cz0 = sz1;
    const float cz1 = 0.0f;

    // foyer
    drawDarkFloorArea(sx0, sz0, sx1, sz1);
    // pasillo
    drawDarkFloorArea(cx0, cz0, cx1, cz1);
}

static void drawBeveledBox(float sx, float h, float sz, float bevel) {
    float bMax = 0.2f * std::fmin(sx, sz);
    float b = clampf(bevel, 0.0f, bMax);

    float x0 = 0, x1 = sx;
    float z0 = 0, z1 = sz;
    float y0 = 0, y1 = h;

    float xl = b, xr = sx - b;
    float zf = b, zb = sz - b;

    glColor4f(1, 1, 1, 1);

    glBegin(GL_QUADS);
    {
        float u0 = 0, u1 = (zb - zf) * UV_SCALE;
        float v0 = 0, v1 = (y1 - y0) * UV_SCALE;

        glNormal3f(1, 0, 0);
        glTexCoord2f(u0, v0); glVertex3f(xr, y0, zf);
        glTexCoord2f(u0, v1); glVertex3f(xr, y1, zf);
        glTexCoord2f(u1, v1); glVertex3f(xr, y1, zb);
        glTexCoord2f(u1, v0); glVertex3f(xr, y0, zb);
    }
    {
        float u0 = 0, u1 = (zb - zf) * UV_SCALE;
        float v0 = 0, v1 = (y1 - y0) * UV_SCALE;

        glNormal3f(-1, 0, 0);
        glTexCoord2f(u0, v0); glVertex3f(xl, y0, zb);
        glTexCoord2f(u0, v1); glVertex3f(xl, y1, zb);
        glTexCoord2f(u1, v1); glVertex3f(xl, y1, zf);
        glTexCoord2f(u1, v0); glVertex3f(xl, y0, zf);
    }
    {
        float u0 = 0, u1 = (xr - xl) * UV_SCALE;
        float v0 = 0, v1 = (y1 - y0) * UV_SCALE;

        glNormal3f(0, 0, 1);
        glTexCoord2f(u0, v0); glVertex3f(xl, y0, zb);
        glTexCoord2f(u0, v1); glVertex3f(xl, y1, zb);
        glTexCoord2f(u1, v1); glVertex3f(xr, y1, zb);
        glTexCoord2f(u1, v0); glVertex3f(xr, y0, zb);
    }
    {
        float u0 = 0, u1 = (xr - xl) * UV_SCALE;
        float v0 = 0, v1 = (y1 - y0) * UV_SCALE;

        glNormal3f(0, 0, -1);
        glTexCoord2f(u0, v0); glVertex3f(xr, y0, zf);
        glTexCoord2f(u0, v1); glVertex3f(xr, y1, zf);
        glTexCoord2f(u1, v1); glVertex3f(xl, y1, zf);
        glTexCoord2f(u1, v0); glVertex3f(xl, y0, zf);
    }
    {
        float u0 = 0, u1 = (xr - xl) * UV_SCALE;
        float v0 = 0, v1 = (zb - zf) * UV_SCALE;

        glNormal3f(0, 1, 0);
        glTexCoord2f(u0, v0); glVertex3f(xl, y1, zf);
        glTexCoord2f(u0, v1); glVertex3f(xl, y1, zb);
        glTexCoord2f(u1, v1); glVertex3f(xr, y1, zb);
        glTexCoord2f(u1, v0); glVertex3f(xr, y1, zf);
    }
    {
        glNormal3f(0, -1, 0);
        glTexCoord2f(0, 0); glVertex3f(x0, y0, z0);
        glTexCoord2f(0, 1); glVertex3f(x0, y0, z1);
        glTexCoord2f(1, 1); glVertex3f(x1, y0, z1);
        glTexCoord2f(1, 0); glVertex3f(x1, y0, z0);
    }
    glEnd();

    const float diag = b * 1.41421356f;
    const float uDiag = diag * UV_SCALE;
    const float vY = (h)*UV_SCALE;

    glBegin(GL_QUADS);
    glNormal3f(0.707f, 0, 0.707f);
    glTexCoord2f(0, 0);      glVertex3f(xr, 0, zb);
    glTexCoord2f(0, vY);     glVertex3f(xr, h, zb);
    glTexCoord2f(uDiag, vY); glVertex3f(x1, h, z1);
    glTexCoord2f(uDiag, 0);  glVertex3f(x1, 0, z1);

    glNormal3f(0.707f, 0, -0.707f);
    glTexCoord2f(0, 0);      glVertex3f(xr, 0, zf);
    glTexCoord2f(0, vY);     glVertex3f(xr, h, zf);
    glTexCoord2f(uDiag, vY); glVertex3f(x1, h, 0);
    glTexCoord2f(uDiag, 0);  glVertex3f(x1, 0, 0);

    glNormal3f(-0.707f, 0, 0.707f);
    glTexCoord2f(0, 0);      glVertex3f(xl, 0, zb);
    glTexCoord2f(0, vY);     glVertex3f(xl, h, zb);
    glTexCoord2f(uDiag, vY); glVertex3f(0, h, z1);
    glTexCoord2f(uDiag, 0);  glVertex3f(0, 0, z1);

    glNormal3f(-0.707f, 0, -0.707f);
    glTexCoord2f(0, 0);      glVertex3f(xl, 0, zf);
    glTexCoord2f(0, vY);     glVertex3f(xl, h, zf);
    glTexCoord2f(uDiag, vY); glVertex3f(0, h, 0);
    glTexCoord2f(uDiag, 0);  glVertex3f(0, 0, 0);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glColor3f(0.18f, 0.18f, 0.22f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(xl, h, zf);
    glVertex3f(xl, h, zb);
    glVertex3f(xr, h, zb);
    glVertex3f(xr, h, zf);
    glEnd();
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

static void drawSkyEquirectInternal(float radius) {
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    if (skyFlipV) {
        glScalef(1.0f, -1.0f, 1.0f);
        glTranslatef(0.0f, -1.0f, 0.0f);
    }
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glTranslatef(camX, camY, camZ);

    glRotatef(skyYawDeg, 0, 1, 0);
    glRotatef(skyPitchDeg, 1, 0, 0);
    glRotatef(skyRollDeg, 0, 0, 1);

    glBindTexture(GL_TEXTURE_2D, texSkyEquirect);

    GLUquadric* q = gluNewQuadric();
    gluQuadricTexture(q, GL_TRUE);
    gluQuadricNormals(q, GLU_NONE);

    const int slices = 64;
    const int stacks = 48;
    gluSphere(q, radius, slices, stacks);

    gluDeleteQuadric(q);
    glPopMatrix();

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, 0);
}

static void drawAABB_AsBeveled(const AABB& b, float bevel) {
    glPushMatrix();
    glTranslatef(b.minx, 0.0f, b.minz);
    drawBeveledBox(b.maxx - b.minx, wallH, b.maxz - b.minz, bevel);
    glPopMatrix();
}

static void drawGreenDiamond() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT);

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);

    GLfloat ambient[] = { 0.0f, 0.25f, 0.0f, 1.0f };
    GLfloat diffuse[] = { 0.1f, 0.9f,  0.1f, 1.0f };
    GLfloat specular[] = { 0.4f, 1.0f,  0.4f, 1.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT, GL_SHININESS, 64.0f);

    const float h = 1.0f;
    const float r = 0.5f;

    const GLfloat top[3] = { 0.0f,  h,   0.0f };
    const GLfloat bottom[3] = { 0.0f, -h,   0.0f };
    const GLfloat e1[3] = { r,    0.0f, 0.0f };
    const GLfloat e2[3] = { 0.0f, 0.0f, r };
    const GLfloat e3[3] = { -r,   0.0f, 0.0f };
    const GLfloat e4[3] = { 0.0f, 0.0f, -r };

    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3fv(top); glVertex3fv(e1); glVertex3fv(e2);
    glVertex3fv(top); glVertex3fv(e2); glVertex3fv(e3);
    glVertex3fv(top); glVertex3fv(e3); glVertex3fv(e4);
    glVertex3fv(top); glVertex3fv(e4); glVertex3fv(e1);

    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3fv(bottom); glVertex3fv(e2); glVertex3fv(e1);
    glVertex3fv(bottom); glVertex3fv(e3); glVertex3fv(e2);
    glVertex3fv(bottom); glVertex3fv(e4); glVertex3fv(e3);
    glVertex3fv(bottom); glVertex3fv(e1); glVertex3fv(e4);
    glEnd();

    glPopAttrib();
}

static void drawPortal(float x, float y, float z) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glPushMatrix();

    glTranslatef(x, y, z);

    float dx = camX - x;
    float dz = camZ - z;

    float yawToCam = atan2f(dx, dz) * 180.0f / (float)M_PI;
    glRotatef(yawToCam, 0.0f, 1.0f, 0.0f);

    float t = glutGet(GLUT_ELAPSED_TIME) * 0.001f;
    glRotatef(60.0f * t, 0.0f, 0.0f, 1.0f);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    const int   SEG = 72;
    const float innerR = 0.90f;
    const float outerR = 1.20f;

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.15f, 0.8f, 1.0f, 0.95f);
    glVertex3f(0.0f, 0.0f, 0.0f);

    for (int i = 0; i <= SEG; ++i) {
        float ang = (2.0f * (float)M_PI * i) / SEG;

        float r = innerR + 0.08f * sinf(3.0f * ang + 2.5f * t);

        float g = 0.6f + 0.3f * sinf(ang * 2.0f + t);
        float b = 1.0f;
        float a = 0.65f + 0.25f * sinf(ang * 4.0f + 1.5f * t);

        glColor4f(0.0f, g, b, a);
        glVertex3f(r * cosf(ang), r * sinf(ang), 0.0f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= SEG; ++i) {
        float ang = (2.0f * (float)M_PI * i) / SEG;

        float pulse = 0.5f + 0.5f * sinf(4.0f * t + 3.0f * ang);

        float r0 = innerR;
        float r1 = outerR + 0.05f * pulse;

        glColor4f(0.1f, 0.9f, 1.0f, 1.0f);
        glVertex3f(r1 * cosf(ang), r1 * sinf(ang), 0.0f);

        glColor4f(0.0f, 0.6f, 1.0f, 0.35f);
        glVertex3f(r0 * cosf(ang), r0 * sinf(ang), 0.0f);
    }
    glEnd();

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glColor4f(0.1f, 0.55f, 1.0f, 0.18f);
    GLUquadric* q = gluNewQuadric();
    gluSphere(q, outerR * 1.05f, 32, 16);
    gluDeleteQuadric(q);

    glDepthMask(GL_TRUE);
    glPopMatrix();
    glPopAttrib();
}

// =========================
//  API pública (Render.h)
// =========================

void initTextures() {
    glEnable(GL_TEXTURE_2D);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // Fácil
    texWallEasy = loadTextureSTB("textures/wall5.jpg");
    texSkyEquirectEasy = loadTextureEquirect("textures/panorama.jpg");

    // Media / Hard
    texWallMedium = loadTextureSTB("textures/wall.jpg");
    texSkyEquirectMedium = loadTextureEquirect("textures/panorama2.jpg");

    // Fondo del menú
    texMenuBackground = loadTextureSTB(menuBackgroundImage); // ajusta ruta si hace falta

    // Por defecto, empezamos en fácil
    texWall = texWallEasy;
    texSkyEquirect = texSkyEquirectEasy;
}

void setTexturesForDifficulty(Difficulty d) {
    switch (d) {
    case Difficulty::EASY:
        texWall = texWallEasy;
        texSkyEquirect = texSkyEquirectEasy;
        break;
    case Difficulty::MEDIUM:
        texWall = texWallMedium;
        texSkyEquirect = texSkyEquirectMedium;
        break;
    case Difficulty::HARD:
        // por ahora, igual que medio
        texWall = texWallMedium;
        texSkyEquirect = texSkyEquirectMedium;
        break;
    }
}

void drawSkyEquirect(float radius) {
    if (texSkyEquirect == 0) return;
    drawSkyEquirectInternal(radius);
}

void drawMaze() {
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glColor4f(1, 1, 1, 1);

    // piso del laberinto
    drawDarkFloorArea(0.0f, 0.0f, gMapW * CELL, gMapH * CELL);

    // paredes fusionadas (greedy)
    glBindTexture(GL_TEXTURE_2D, texWall);
    for (const auto& r : wallRects) {
        glPushMatrix();
        glTranslatef(r.x * CELL, 0.0f, r.z * CELL);
        drawBeveledBox(r.w * CELL, wallH, r.l * CELL, 0.12f);
        glPopMatrix();
    }

    // foyer y corredor
    drawFoyerCorridorFloors();

    // sala final (piso)
    drawEndRoomFloor();

    // muros extra/decor
    for (const auto& w : extraWalls)
        drawAABB_AsBeveled(w, 0.12f);
    for (const auto& w : decorWalls)
        drawAABB_AsBeveled(w, 0.12f);

    // portal en la sala final
    {
        const float centerX = ENTRANCE_CX();
        const float labEndZ = gMapH * CELL;
        const float roomD = 3.0f * CELL;

        const float portalZ = labEndZ + 0.5f * roomD;
        const float portalY = 1.5f;

        drawPortal(centerX, portalY, portalZ);
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    // rombos verdes
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);

    float t = glutGet(GLUT_ELAPSED_TIME) * 0.001f;

    for (const auto& c : greenPrisms) {
        if (c.z < 0 || c.z >= gMapH || c.x < 0 || c.x >= gMapW)
            continue;
        if (maze[c.z][c.x] != 0)
            continue;

        float cx = (c.x + 0.5f) * CELL;
        float cz = (c.z + 0.5f) * CELL;

        glPushMatrix();
        glTranslatef(cx, 1.0f, cz);
        glRotatef(t * 60.0f, 0, 1, 0);
        glScalef(0.5f, 0.5f, 0.5f);
        drawGreenDiamond();
        glPopMatrix();
    }
}

void drawCircleReticle(float radiusPx, int seg) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    float cx = winW * 0.5f;
    float cy = winH * 0.5f;

    glLineWidth(2.0f);
    glColor3f(0.95f, 0.95f, 0.95f);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < seg; ++i) {
        float t = i * (2.0f * (float)M_PI / seg);
        glVertex2f(cx + radiusPx * cosf(t), cy + radiusPx * sinf(t));
    }
    glEnd();

    glPointSize(4.0f);
    glBegin(GL_POINTS);
    glVertex2f(cx, cy);
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// =========================
//  Menús MAZE CODING
// =========================

void drawMainMenu() {
    beginMenu2D();
    drawMenuBackground();

    // Título "MAZE CODING"
    std::string title = "MAZE CODING";
    float scale = 0.40f;
    float titleX = winW * 0.02f;
    float titleY = winH / 2.0f;

    float pulseTitle = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.006f) + 1.0f) * 0.5f;
    float neonR = 0.1f + 0.9f * pulseTitle;
    float neonG = 1.0f;
    float neonB = 0.1f + 0.9f * pulseTitle;

    glPushMatrix();
    glTranslatef(titleX, titleY, 0);
    glScalef(scale, scale, 1);
    glLineWidth(5);

    glColor3f(neonR, neonG, neonB);
    glPushMatrix();
    glTranslatef(-4, -4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(4, 4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);

    glPopMatrix();

    float buttonsStartX = winW * 0.7f;
    float buttonsStartY = winH * 0.75f;
    float stepY = 100.0f;

    // Copiamos las opciones base y cambiamos el texto del primer botón
    std::vector<std::string> opts = mainMenuOptions;
    if (gGameMode == GameMode::MENU_PAUSE)
        opts[0] = "REANUDAR";
    else
        opts[0] = "INICIAR";

    drawMenuOptions(opts, menuMainSelected,
        buttonsStartX, buttonsStartY, stepY);

    endMenu2D();
}

void drawDifficultyMenu() {
    beginMenu2D();
    drawMenuBackground();

    // Título grande
    std::string title = "MAZE CODING";
    float scale = 0.40f;
    float titleX = winW * 0.02f;
    float titleY = winH / 2.0f;

    float pulseTitle = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.006f) + 1.0f) * 0.5f;
    float neonR = 0.1f + 0.9f * pulseTitle;
    float neonG = 1.0f;
    float neonB = 0.1f + 0.9f * pulseTitle;

    glPushMatrix();
    glTranslatef(titleX, titleY, 0);
    glScalef(scale, scale, 1);
    glLineWidth(5);

    glColor3f(neonR, neonG, neonB);
    glPushMatrix();
    glTranslatef(-4, -4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(4, 4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);

    glPopMatrix();

    float buttonsStartX = winW * 0.7f;
    float buttonsStartY = winH * 0.75f;
    float stepY = 100.0f;

    // Título "DIFICULTAD"
    const char* submenuTitle = "DIFICULTAD";
    void* submenuTitleFont = GLUT_BITMAP_HELVETICA_18;
    int         submenuTitleWidth = glutBitmapLengthLocal(submenuTitleFont, submenuTitle);

    float submenuTitleX = buttonsStartX + (250 - submenuTitleWidth) / 2.0f;
    float submenuTitleY = buttonsStartY + 80.0f;

    GLfloat submenuTitleColor[4] = { 0.2f, 1.0f, 0.2f, 1.0f };
    float pulseSubmenu = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.006f) + 1.0f) * 0.5f;
    submenuTitleColor[0] = 0.2f + 0.1f * pulseSubmenu;
    submenuTitleColor[2] = 0.2f + 0.1f * pulseSubmenu;

    glColor4fv(submenuTitleColor);
    drawBitmapText(submenuTitle, submenuTitleX, submenuTitleY, submenuTitleFont);

    // Opciones de dificultad (usa menuDifficultySelected)
    drawMenuOptions(startSubmenuOptions, menuDifficultySelected,
        buttonsStartX, buttonsStartY, stepY);

    endMenu2D();
}

void drawControlsScreen() {
    beginMenu2D();
    drawMenuBackground();

    // Título grande
    std::string title = "MAZE CODING";
    float scale = 0.40f;
    float titleX = winW * 0.02f;
    float titleY = winH / 2.0f;

    float pulseTitle = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.006f) + 1.0f) * 0.5f;
    float neonR = 0.1f + 0.9f * pulseTitle;
    float neonG = 1.0f;
    float neonB = 0.1f + 0.9f * pulseTitle;

    glPushMatrix();
    glTranslatef(titleX, titleY, 0);
    glScalef(scale, scale, 1);
    glLineWidth(5);

    glColor3f(neonR, neonG, neonB);
    glPushMatrix();
    glTranslatef(-4, -4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(4, 4, 0);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    for (char c : title) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);

    glPopMatrix();

    // Texto de controles a la derecha
    float buttonsStartX = winW * 0.7f;
    float buttonsStartY = winH * 0.75f;
    float controlsStepY = 35.0f;

    // Subtítulo "CONTROLES"
    const char* submenuTitle = "CONTROLES";
    void* submenuTitleFont = GLUT_BITMAP_HELVETICA_18;
    int         submenuTitleWidth = glutBitmapLengthLocal(submenuTitleFont, submenuTitle);

    float submenuTitleX = buttonsStartX + (250 - submenuTitleWidth) / 2.0f;
    float submenuTitleY = buttonsStartY + 80.0f;

    GLfloat submenuTitleColor[4] = { 0.2f, 1.0f, 0.2f, 1.0f };
    float pulseSubmenu = (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.006f) + 1.0f) * 0.5f;
    submenuTitleColor[0] = 0.2f + 0.1f * pulseSubmenu;
    submenuTitleColor[2] = 0.2f + 0.1f * pulseSubmenu;

    glColor4fv(submenuTitleColor);
    drawBitmapText(submenuTitle, submenuTitleX, submenuTitleY, submenuTitleFont);

    // Lista de controles
    drawControlsList(controlsText, buttonsStartX, buttonsStartY, controlsStepY);

    endMenu2D();
}
void drawPauseMenuOverlay() {
    beginMenu2D();            // NO hace glClear, sólo cambia a 2D

    // Oscurecer la pantalla (laberinto ya dibujado detrás)
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(winW, 0);
    glVertex2f(winW, winH);
    glVertex2f(0, winH);
    glEnd();

    // Panel un poco por encima del centro
    float panelW = 400.0f;
    float panelH = 260.0f;
    float cx = winW * 0.5f;
    float cy = winH * 0.60f;   // <- subir/bajar aquí

    float x0 = cx - panelW * 0.5f;
    float x1 = cx + panelW * 0.5f;
    float y0 = cy - panelH * 0.5f;
    float y1 = cy + panelH * 0.5f;

    glColor4f(0.06f, 0.06f, 0.10f, 0.90f);
    glBegin(GL_QUADS);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();

    glColor3f(0.3f, 0.9f, 0.3f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();

    // Título "PAUSA"
    std::string title = "PAUSA";
    void* titleFont = GLUT_BITMAP_HELVETICA_18;
    int titleWidth = glutBitmapLengthLocal(titleFont, title.c_str());

    float titleX = cx - titleWidth * 0.5f;
    float titleY = y1 - 40.0f;

    glColor3f(0.9f, 0.9f, 1.0f);
    drawBitmapText(title, titleX, titleY, titleFont);

    // Botones centrados
    float buttonWidth = 250.0f;
    float buttonHeight = 70.0f;
    float buttonsStartX = cx - buttonWidth * 0.5f;
    float buttonsStartY = cy + 20.0f;
    float stepY = 100.0f;

    std::vector<std::string> opts = mainMenuOptions;
    opts[0] = "REANUDAR";

    drawMenuOptions(opts, menuMainSelected,
        buttonsStartX, buttonsStartY, stepY);

    endMenu2D();             // restaura matrices y re-activa depth/light
}
