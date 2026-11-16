#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Dimensões da sala
#define SALA_MEIA_LARGURA 150.0f
#define SALA_ALTURA       160.0f
#define SALA_Z_FUNDO     -120.0f
#define SALA_Z_FRENTE     160.0f

// Dimensões das pilastras
#define BASE_LARGURA       44.0f
#define BASE_ALTURA        12.0f
#define BASE_PROFUNDIDADE  44.0f

#define COLUNA_LARGURA       32.0f
#define COLUNA_ALTURA        58.0f
#define COLUNA_PROFUNDIDADE  32.0f

#define PILASTRA_ALTURA_TOTAL (BASE_ALTURA + COLUNA_ALTURA)
#define TAMANHO_BULE          8.5f

GLdouble obsX = 0.0, obsY = 100.0, obsZ = 240.0;
GLdouble alvoX = 0.0, alvoY = 60.0, alvoZ = -35.0;
GLfloat fAspect = 800.0f / 600.0f;
GLfloat rotacaoBules = 0.0f;

// iluminação básica
void ConfiguraIluminacao(void) {
    GLfloat luzAmbienteGlobal[] = {0.38f, 0.38f, 0.38f, 1.0f};
    GLfloat luzAmbiente[]  = {0.15f, 0.15f, 0.15f, 1.0f};
    GLfloat luzDifusa[]    = {0.60f, 0.60f, 0.58f, 1.0f};
    GLfloat luzEspecular[] = {0.55f, 0.55f, 0.55f, 1.0f};
    GLfloat posicaoLuz[]   = {0.0f, 130.0f, 110.0f, 1.0f};

    GLfloat especularidade[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLint especMaterial = 50;

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, especularidade);
    glMateriali(GL_FRONT_AND_BACK, GL_SHININESS, especMaterial);

    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, luzAmbienteGlobal);

    glLightfv(GL_LIGHT0, GL_AMBIENT, luzAmbiente);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, luzDifusa);
    glLightfv(GL_LIGHT0, GL_SPECULAR, luzEspecular);
    glLightfv(GL_LIGHT0, GL_POSITION, posicaoLuz);
}

void Inicializa(void) {
    glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    ConfiguraIluminacao();

    obsX = 0.0;
    obsY = 100.0;
    obsZ = 240.0;
    alvoX = 0.0;
    alvoY = 60.0;
    alvoZ = -35.0;
    rotacaoBules = 0.0f;
}

void PosicionaObservador(void) {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(obsX, obsY, obsZ,
              alvoX, alvoY, alvoZ,
              0.0, 1.0, 0.0);
}

void EspecificaParametrosVisualizacao(void) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, fAspect, 1.0, 1000.0);
    PosicionaObservador();
}

void Redimensiona(int w, int h) {
    if (h == 0) h = 1;

    glViewport(0, 0, w, h);
    fAspect = (GLfloat)w / (GLfloat)h;

    EspecificaParametrosVisualizacao();
}

void DesenhaParalelepipedo(GLfloat largura, GLfloat altura, GLfloat profundidade) {
    GLfloat hx = largura / 2.0f;
    GLfloat hz = profundidade / 2.0f;

    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-hx, 0.0f,   hz);
        glVertex3f( hx, 0.0f,   hz);
        glVertex3f( hx, altura, hz);
        glVertex3f(-hx, altura, hz);

        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f( hx, 0.0f,   -hz);
        glVertex3f(-hx, 0.0f,   -hz);
        glVertex3f(-hx, altura, -hz);
        glVertex3f( hx, altura, -hz);

        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-hx, 0.0f,   -hz);
        glVertex3f(-hx, 0.0f,    hz);
        glVertex3f(-hx, altura,  hz);
        glVertex3f(-hx, altura, -hz);

        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(hx, 0.0f,    hz);
        glVertex3f(hx, 0.0f,   -hz);
        glVertex3f(hx, altura, -hz);
        glVertex3f(hx, altura,  hz);

        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-hx, altura,  hz);
        glVertex3f( hx, altura,  hz);
        glVertex3f( hx, altura, -hz);
        glVertex3f(-hx, altura, -hz);

        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-hx, 0.0f, -hz);
        glVertex3f( hx, 0.0f, -hz);
        glVertex3f( hx, 0.0f,  hz);
        glVertex3f(-hx, 0.0f,  hz);
    glEnd();
}

void DesenhaTitulo(const char *texto, GLfloat y, GLfloat z, GLfloat escala) {
    int i;
    int len = (int)strlen(texto);
    GLfloat larguraTotal = 0.0f;

    for (i = 0; i < len; i++) {
        larguraTotal += (GLfloat)glutStrokeWidth(GLUT_STROKE_ROMAN, texto[i]);
    }

    glPushMatrix();
        glDisable(GL_LIGHTING);
        glColor3f(0.12f, 0.14f, 0.22f);
        glLineWidth(2.5f);

        glTranslatef(-(larguraTotal * escala) / 2.0f, y, z);
        glScalef(escala, escala, escala);

        for (i = 0; i < len; i++) {
            glutStrokeCharacter(GLUT_STROKE_ROMAN, texto[i]);
        }

        glLineWidth(1.0f);
        glEnable(GL_LIGHTING);
    glPopMatrix();
}

void DesenhaSala(void) {
    GLfloat x = SALA_MEIA_LARGURA;
    GLfloat h = SALA_ALTURA;
    GLfloat zf = SALA_Z_FUNDO;
    GLfloat zp = SALA_Z_FRENTE;

    glBegin(GL_QUADS);
        // Chao
        glColor3f(0.68f, 0.64f, 0.58f);
        glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-x, 0.0f, zp);
        glVertex3f( x, 0.0f, zp);
        glVertex3f( x, 0.0f, zf);
        glVertex3f(-x, 0.0f, zf);

        // Teto
        glColor3f(0.92f, 0.92f, 0.90f);
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-x, h, zf);
        glVertex3f( x, h, zf);
        glVertex3f( x, h, zp);
        glVertex3f(-x, h, zp);

        // Parede central
        glColor3f(0.76f, 0.74f, 0.69f);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-x, 0.0f, zf);
        glVertex3f( x, 0.0f, zf);
        glVertex3f( x, h,    zf);
        glVertex3f(-x, h,    zf);

        // Parede esquerda
        glColor3f(0.84f, 0.82f, 0.77f);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(-x, 0.0f, zp);
        glVertex3f(-x, 0.0f, zf);
        glVertex3f(-x, h,    zf);
        glVertex3f(-x, h,    zp);

        // parede direita
        glColor3f(0.84f, 0.82f, 0.77f);
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(x, 0.0f, zf);
        glVertex3f(x, 0.0f, zp);
        glVertex3f(x, h,    zp);
        glVertex3f(x, h,    zf);


    glEnd();

    glDisable(GL_LIGHTING);
    glColor3f(0.32f, 0.30f, 0.28f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
        glVertex3f(-x + 0.2f, 0.2f,     zf + 0.2f); glVertex3f( x - 0.2f, 0.2f,     zf + 0.2f);
        glVertex3f( x - 0.2f, 0.2f,     zf + 0.2f); glVertex3f( x - 0.2f, h - 0.2f, zf + 0.2f);
        glVertex3f( x - 0.2f, h - 0.2f, zf + 0.2f); glVertex3f(-x + 0.2f, h - 0.2f, zf + 0.2f);
        glVertex3f(-x + 0.2f, h - 0.2f, zf + 0.2f); glVertex3f(-x + 0.2f, 0.2f,     zf + 0.2f);

        glVertex3f(-x + 0.2f, 0.2f,     zf + 0.2f); glVertex3f(-x + 0.2f, 0.2f,     zp);
        glVertex3f( x - 0.2f, 0.2f,     zf + 0.2f); glVertex3f( x - 0.2f, 0.2f,     zp);
        glVertex3f(-x + 0.2f, h - 0.2f, zf + 0.2f); glVertex3f(-x + 0.2f, h - 0.2f, zp);
        glVertex3f( x - 0.2f, h - 0.2f, zf + 0.2f); glVertex3f( x - 0.2f, h - 0.2f, zp);


    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);

    // Título na parede central
    DesenhaTitulo("Museu dos consoles", 125.0f, zf + 1.0f, 0.13f);
}

// desenha uma pilastra (base + coluna)
void DesenhaPilastra(GLfloat x, GLfloat z) {
    glPushMatrix();
        glTranslatef(x, 0.0f, z);

        glColor3f(0.54f, 0.54f, 0.58f);
        DesenhaParalelepipedo(BASE_LARGURA, BASE_ALTURA, BASE_PROFUNDIDADE);

        glPushMatrix();
            glTranslatef(0.0f, BASE_ALTURA, 0.0f);
            glColor3f(0.84f, 0.84f, 0.87f);
            DesenhaParalelepipedo(COLUNA_LARGURA, COLUNA_ALTURA, COLUNA_PROFUNDIDADE);
        glPopMatrix();
    glPopMatrix();
}

void DesenhaBule(GLfloat x, GLfloat yTopoPilastra, GLfloat z,
                 GLfloat r, GLfloat g, GLfloat b) {
    GLfloat yCentro = yTopoPilastra + 0.7875f * TAMANHO_BULE;

    glPushMatrix();
        glTranslatef(x, yCentro, z);
        glRotatef(rotacaoBules, 0.0f, 1.0f, 0.0f);
        glColor3f(r, g, b);
        glutSolidTeapot(TAMANHO_BULE);
    glPopMatrix();
}

void DesenhaCena(void) {
    GLfloat posX[3] = {-80.0f, 0.0f, 80.0f};
    GLfloat posZ = -35.0f;
    GLfloat coresBules[3][3] = {
        {0.80f, 0.25f, 0.20f},  // Bule esquerdo
        {0.20f, 0.55f, 0.75f},  // Bule central
        {0.82f, 0.65f, 0.22f}   // Bule direito
    };
    int i;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    PosicionaObservador();

    GLfloat posicaoLuz[] = {0.0f, 130.0f, 110.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, posicaoLuz);

    DesenhaSala();

    for (i = 0; i < 3; i++) {
        DesenhaPilastra(posX[i], posZ);
        DesenhaBule(posX[i], PILASTRA_ALTURA_TOTAL, posZ,
                    coresBules[i][0], coresBules[i][1], coresBules[i][2]);
    }

    glutSwapBuffers();
}

void GerenciaTeclado(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    switch (key) {
        case 'w':
        case 'W':
            obsZ -= 10.0;
            break;
        case 's':
        case 'S':
            obsZ += 10.0;
            break;
        case 'a':
        case 'A':
            obsX -= 10.0;
            break;
        case 'd':
        case 'D':
            obsX += 10.0;
            break;
        case 'r':
        case 'R':
            rotacaoBules += 5.0f;
            break;
        case '0':
            Inicializa();
            break;
        case 27: // ESC
            exit(0);
    }
    glutPostRedisplay();
}

void teclasEspeciais(int key, int x, int y) {
    (void)x;
    (void)y;

    switch (key) {
        case GLUT_KEY_LEFT:
            obsX -= 10.0;
            break;
        case GLUT_KEY_RIGHT:
            obsX += 10.0;
            break;
        case GLUT_KEY_UP:
            obsY += 10.0;
            break;
        case GLUT_KEY_DOWN:
            obsY -= 10.0;
            break;
        case GLUT_KEY_HOME:
            obsZ += 10.0;
            break;
        case GLUT_KEY_END:
            obsZ -= 10.0;
            break;
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(200, 100);
    glutCreateWindow("Museu dos Consoles");

    glutDisplayFunc(DesenhaCena);
    glutReshapeFunc(Redimensiona);
    glutKeyboardFunc(GerenciaTeclado);
    glutSpecialFunc(teclasEspeciais);

    Inicializa();
    glutMainLoop();

    return 0;
}
