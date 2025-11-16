#pragma once

// Manejo de teclado "normal" (ASCII)
void keyboardDown(unsigned char key, int x, int y);
void keyboardUp(unsigned char key, int x, int y);

// Movimiento pasivo del ratón (mirar alrededor)
void passiveMotion(int x, int y);

// Click del ratón (para menús y capturar/liberar el cursor)
void mouseButton(int button, int state, int x, int y);

// Teclas especiales (F11, flechas, etc.)
void specialKeys(int key, int x, int y);
