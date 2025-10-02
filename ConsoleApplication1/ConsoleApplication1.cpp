#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <string>

using namespace std;

float pedirNumero(string mensaje) {
    float valor;
    while (true) {
        cout << mensaje;
        cin >> valor;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Error: ingresa un numero valido.\n";
        }
        else {
            break;
        }
    }
    return valor;
}
class Figura {
public:
    virtual void dibujar() = 0;
    virtual void calcular() = 0;
    virtual string info() = 0;
    virtual ~Figura() {}
};

class Circulo : public Figura {
    float radio, area, perimetro;
public:
    Circulo(float r) : radio(r) { calcular(); }
    void calcular() {
        area = 3.1416f * radio * radio;
        perimetro = 2 * 3.1416f * radio;
    }
    void dibujar() {
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; i++) {
            float ang = i * 3.1416 / 180;
            glVertex2f(400 + cos(ang) * radio * 60, 300 + sin(ang) * radio * 60);
        }
        glEnd();
    }
    string info() {
        return "Radio=" + to_string(radio) +
            " | Area=" + to_string(area) +
            " | Perimetro=" + to_string(perimetro);
    }
};

class Cuadrado : public Figura {
    float lado, area, perimetro;
public:
    Cuadrado(float l) : lado(l) { calcular(); }
    void calcular() {
        area = lado * lado;
        perimetro = 4 * lado;
    }
    void dibujar() {
        glBegin(GL_QUADS);
        glVertex2f(300, 200);
        glVertex2f(300 + lado * 60, 200);
        glVertex2f(300 + lado * 60, 200 + lado * 60);
        glVertex2f(300, 200 + lado * 60);
        glEnd();
    }
    string info() {
        return "Lado=" + to_string(lado) +
            " | Area=" + to_string(area) +
            " | Perimetro=" + to_string(perimetro);
    }
};

class Rectangulo : public Figura {
    float base, altura, area, perimetro;
public:
    Rectangulo(float b, float h) : base(b), altura(h) { calcular(); }
    void calcular() {
        area = base * altura;
        perimetro = 2 * (base + altura);
    }
    void dibujar() {
        glBegin(GL_QUADS);
        glVertex2f(300, 200);
        glVertex2f(300 + base * 80, 200);
        glVertex2f(300 + base * 80, 200 + altura * 60);
        glVertex2f(300, 200 + altura * 60);
        glEnd();
    }
    string info() {
        return "Base=" + to_string(base) + ", Altura=" + to_string(altura) +
            " | Area=" + to_string(area) +
            " | Perimetro=" + to_string(perimetro);
    }
};

class Triangulo : public Figura {
    float base, altura, area, perimetro;
public:
    Triangulo(float b, float h) : base(b), altura(h) { calcular(); }
    void calcular() {
        area = (base * altura) / 2;
        float lado = sqrt((base / 2) * (base / 2) + altura * altura);
        perimetro = base + 2 * lado;
    }
    void dibujar() {
        glBegin(GL_TRIANGLES);
        glVertex2f(350, 200);
        glVertex2f(350 + base * 80, 200);
        glVertex2f(350 + (base * 80) / 2, 200 + altura * 80);
        glEnd();
    }
    string info() {
        return "Base=" + to_string(base) + ", Altura=" + to_string(altura) +
            " | Area=" + to_string(area) +
            " | Perimetro=" + to_string(perimetro);
    }
};
int opcion = 0; // 0=menu, 1=circle, 2=square, 3=rect, 4=tri
Figura* figura = nullptr;

void drawText(float x, float y, string text) {
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    if (opcion == 0) {
        glColor3f(0.7, 0.1, 0.1); // círculo
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; i++) {
            float ang = i * 3.1416 / 180;
            glVertex2f(150 + cos(ang) * 50, 400 + sin(ang) * 50);
        }
        glEnd();

        glColor3f(0.1, 0.6, 0.1); // cuadrado
        glBegin(GL_QUADS);
        glVertex2f(300, 350);
        glVertex2f(400, 350);
        glVertex2f(400, 450);
        glVertex2f(300, 450);
        glEnd();

        glColor3f(0.1, 0.1, 0.7); // rectángulo
        glBegin(GL_QUADS);
        glVertex2f(450, 370);
        glVertex2f(600, 370);
        glVertex2f(600, 430);
        glVertex2f(450, 430);
        glEnd();

        glColor3f(0.9, 0.5, 0.1); // triángulo
        glBegin(GL_TRIANGLES);
        glVertex2f(700, 350);
        glVertex2f(800, 350);
        glVertex2f(750, 450);
        glEnd();

        glColor3f(0, 0, 0);
        drawText(300, 500, "Haz click en una figura para seleccionarla");
    }
    else {
        if (figura) {
            glColor3f(0.2, 0.6, 0.9);
            figura->dibujar();

            glColor3f(0, 0, 0);
            drawText(50, 550, figura->info());
            drawText(50, 50, "Presiona 'm' para regresar al menu");
        }
    }

    glFlush();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN && opcion == 0) {
        int h = glutGet(GLUT_WINDOW_HEIGHT);
        int my = h - y;

        if ((x - 150) * (x - 150) + (my - 400) * (my - 400) <= 50 * 50) { // Círculo
            opcion = 1;
            float r = pedirNumero("Introduce radio: ");
            figura = new Circulo(r);
        }
        else if (x >= 300 && x <= 400 && my >= 350 && my <= 450) { // Cuadrado
            opcion = 2;
            float l = pedirNumero("Introduce lado: ");
            figura = new Cuadrado(l);
        }
        else if (x >= 450 && x <= 600 && my >= 370 && my <= 430) { // Rectángulo
            opcion = 3;
            float b = pedirNumero("Introduce base: ");
            float h2 = pedirNumero("Introduce altura: ");
            figura = new Rectangulo(b, h2);
        }
        else if (x >= 700 && x <= 800 && my >= 350 && my <= 450) { // Triángulo
            opcion = 4;
            float b = pedirNumero("Introduce base: ");
            float h2 = pedirNumero("Introduce altura: ");
            figura = new Triangulo(b, h2);
        }
    }
    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 'm') {
        opcion = 0;
        if (figura) {
            delete figura;
            figura = nullptr;
        }
    }
    glutPostRedisplay();
}

void init() {
    glClearColor(1, 1, 1, 1);
    glColor3f(0, 0, 0);
    gluOrtho2D(0, 900, 0, 600);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(900, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Practica 5 - Figuras como botones");

    init();
    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}
