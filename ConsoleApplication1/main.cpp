#include <GL/glut.h>

#include "Game.h"
#include "Input.h"

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    int screenW = glutGet(GLUT_SCREEN_WIDTH);
    int screenH = glutGet(GLUT_SCREEN_HEIGHT);

    glutInitWindowSize(winW, winH);
    glutInitWindowPosition((screenW - winW) / 2, (screenH - winH) / 2);
    glutCreateWindow("Laberinto");

    initGL();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutPassiveMotionFunc(passiveMotion);
    glutMouseFunc(mouseButton);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(16, update, 16);

    yaw = 0.0f;
    pitch = 0.0f;

    // No capturamos raton al inicio: estamos en el menu
    // (mouseCaptured=false ya en initGL)

    glutMainLoop();
    return 0;
}
