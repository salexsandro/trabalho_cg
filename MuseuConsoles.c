#include <GL/glut.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Dimensões da sala
#define SALA_MEIA_LARGURA 150.0f
#define SALA_ALTURA       160.0f
#define SALA_Z_FUNDO     -120.0f
#define SALA_Z_FRENTE     160.0f

// Dimensões das pilastras
#define BASE_LARGURA       44.0f
#define BASE_ALTURA        14.0f
#define BASE_PROFUNDIDADE  44.0f

#define COLUNA_LARGURA       32.0f
#define COLUNA_ALTURA        58.0f
#define COLUNA_PROFUNDIDADE  32.0f

#define PILASTRA_ALTURA_TOTAL (BASE_ALTURA + COLUNA_ALTURA)
#define TAMANHO_BULE          8.5f

// Pequeno suporte sob cada bule
#define SUPORTE_LARGURA       16.0f
#define SUPORTE_ALTURA         2.0f
#define SUPORTE_TOPO_LARGURA  12.0f
#define SUPORTE_TOPO_ALTURA    1.0f
#define SUPORTE_ALTURA_TOTAL  (SUPORTE_ALTURA + SUPORTE_TOPO_ALTURA)

#define SPOT_OFFSET        11.0f
#define SPOT_BASE_LARGURA  3.8f
#define SPOT_BASE_ALTURA   1.2f
#define SPOT_LUZ_LARGURA   2.4f
#define SPOT_LUZ_ALTURA    0.45f

static const GLfloat SPOT_CANTOS[4][2] = {
    {-SPOT_OFFSET, -SPOT_OFFSET},
    { SPOT_OFFSET, -SPOT_OFFSET},
    {-SPOT_OFFSET,  SPOT_OFFSET},
    { SPOT_OFFSET,  SPOT_OFFSET}
};

GLdouble obsX = 0.0, obsY = 100.0, obsZ = 240.0;
GLdouble alvoX = 0.0, alvoY = 60.0, alvoZ = -35.0;
GLfloat fAspect = 800.0f / 600.0f;
GLfloat rotacaoBules = 0.0f;

// iluminação básica e luzes spot das pilastras
void ConfiguraIluminacao(void) {
    GLfloat luzAmbienteGlobal[] = {0.28f, 0.28f, 0.30f, 1.0f};
    GLfloat luzAmbiente[]  = {0.10f, 0.10f, 0.10f, 1.0f};
    GLfloat luzDifusa[]    = {0.48f, 0.48f, 0.46f, 1.0f};
    GLfloat luzEspecular[] = {0.40f, 0.40f, 0.40f, 1.0f};
    GLfloat posicaoLuz[]   = {0.0f, 130.0f, 110.0f, 1.0f};

    GLfloat spotAmbiente[]  = {0.0f, 0.0f, 0.0f, 1.0f};
    GLfloat spotDifusa[]    = {1.0f, 0.92f, 0.70f, 1.0f};
    GLfloat spotEspecular[] = {1.0f, 0.96f, 0.80f, 1.0f};

    GLfloat especularidade[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLint especMaterial = 50;
    int i;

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

    for (i = 0; i < 4; i++) {
        GLenum luz = GL_LIGHT1 + i;
        glEnable(luz);
        glLightfv(luz, GL_AMBIENT, spotAmbiente);
        glLightfv(luz, GL_DIFFUSE, spotDifusa);
        glLightfv(luz, GL_SPECULAR, spotEspecular);
        glLightf(luz, GL_SPOT_CUTOFF, 65.0f);
        glLightf(luz, GL_SPOT_EXPONENT, 3.0f);
        glLightf(luz, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(luz, GL_LINEAR_ATTENUATION, 0.004f);
        glLightf(luz, GL_QUADRATIC_ATTENUATION, 0.0001f);
    }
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

// Ativa ou desativa as 4 luzes spot das pilastras
void DefineEstadoSpots(int ativo) {
    int i;
    for (i = 0; i < 4; i++) {
        if (ativo) {
            glEnable(GL_LIGHT1 + i);
        } else {
            glDisable(GL_LIGHT1 + i);
        }
    }
}

void PosicionaSpotsPilastra(GLfloat x, GLfloat yTopo, GLfloat z) {
    GLfloat yLuz = yTopo + SPOT_BASE_ALTURA + SPOT_LUZ_ALTURA;
    int i;

    for (i = 0; i < 4; i++) {
        GLfloat _x = SPOT_CANTOS[i][0];
        GLfloat _z = SPOT_CANTOS[i][1];
        GLfloat pos[] = {x + _x, yLuz, z + _z, 1.0f};
        GLfloat dir[] = {-_x, 7.5f, -_z};
        GLenum luz = GL_LIGHT1 + i;

        glLightfv(luz, GL_POSITION, pos);
        glLightfv(luz, GL_SPOT_DIRECTION, dir);
    }
}

// Desenha as 4 bases luminosas spot nos cantos do topo da pilastra
void DesenhaBasesSpot(GLfloat x, GLfloat yTopo, GLfloat z) {
    GLfloat emissaoAcesa[] = {1.0f, 0.95f, 0.72f, 1.0f};
    GLfloat emissaoZero[]  = {0.0f, 0.0f, 0.0f, 1.0f};
    int i;

    for (i = 0; i < 4; i++) {
        GLfloat dx = SPOT_CANTOS[i][0];
        GLfloat dz = SPOT_CANTOS[i][1];

        glPushMatrix();
            glTranslatef(x + dx, yTopo, z + dz);

            glColor3f(0.20f, 0.20f, 0.24f);
            DesenhaParalelepipedo(SPOT_BASE_LARGURA, SPOT_BASE_ALTURA, SPOT_BASE_LARGURA);

            glTranslatef(0.0f, SPOT_BASE_ALTURA, 0.0f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissaoAcesa);
            glColor3f(1.0f, 0.96f, 0.78f);
            DesenhaParalelepipedo(SPOT_LUZ_LARGURA, SPOT_LUZ_ALTURA, SPOT_LUZ_LARGURA);

            glTranslatef(0.0f, SPOT_LUZ_ALTURA, 0.0f);
            glScalef(1.0f, 0.55f, 1.0f);
            glutSolidSphere(1.15f, 14, 14);
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissaoZero);
        glPopMatrix();
    }
}

// Desenha um tronco de cone translúcido para o feixe de luz spot
void DesenhaTroncoConeFeixe(GLfloat x0, GLfloat y0, GLfloat z0,
                            GLfloat x1, GLfloat y1, GLfloat z1,
                            GLfloat rBase, GLfloat rTopo) {
    const int segmentos = 24;
    int s;

    glBegin(GL_QUAD_STRIP);
    for (s = 0; s <= segmentos; s++) {
        GLfloat ang = (GLfloat)(2.0 * M_PI * s / segmentos);
        GLfloat ca = cosf(ang);
        GLfloat sa = sinf(ang);

        glColor4f(1.0f, 0.94f, 0.65f, 0.40f);
        glVertex3f(x0 + rBase * ca, y0, z0 + rBase * sa);

        glColor4f(1.0f, 0.94f, 0.65f, 0.0f);
        glVertex3f(x1 + rTopo * ca, y1, z1 + rTopo * sa);
    }
    glEnd();
}

// Desenha os 4 feixes cônicos de luz subindo da base em direção ao objeto
void DesenhaFeixesSpot(GLfloat x, GLfloat yTopo, GLfloat z) {
    GLfloat yLuz = yTopo + SPOT_BASE_ALTURA + SPOT_LUZ_ALTURA;
    GLfloat yTopoFeixe = yTopo + 18.0f;
    int i;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    for (i = 0; i < 4; i++) {
        GLfloat dx = SPOT_CANTOS[i][0];
        GLfloat dz = SPOT_CANTOS[i][1];
        GLfloat x0 = x + dx;
        GLfloat z0 = z + dz;
        GLfloat x1 = x + dx * 0.20f;
        GLfloat z1 = z + dz * 0.20f;

        DesenhaTroncoConeFeixe(x0, yLuz, z0, x1, yTopoFeixe, z1, 1.15f, 5.2f);
        DesenhaTroncoConeFeixe(x0, yLuz, z0, x1, yTopoFeixe, z1, 0.65f, 2.6f);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// desenha uma pilastra (base + coluna + 4 bases luminosas spot)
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

    DesenhaBasesSpot(x, PILASTRA_ALTURA_TOTAL, z);
}

void DesenhaBule(GLfloat x, GLfloat yTopoPilastra, GLfloat z,
                 GLfloat r, GLfloat g, GLfloat b) {
    GLfloat yCentro = yTopoPilastra + SUPORTE_ALTURA_TOTAL + 0.7875f * TAMANHO_BULE;

    // Suporte em dois degraus entre a pilastra e o bule
    glPushMatrix();
        glTranslatef(x, yTopoPilastra, z);
        glColor3f(0.30f, 0.30f, 0.34f);
        DesenhaParalelepipedo(SUPORTE_LARGURA, SUPORTE_ALTURA, SUPORTE_LARGURA);
        glTranslatef(0.0f, SUPORTE_ALTURA, 0.0f);
        glColor3f(0.62f, 0.55f, 0.36f);
        DesenhaParalelepipedo(SUPORTE_TOPO_LARGURA, SUPORTE_TOPO_ALTURA, SUPORTE_TOPO_LARGURA);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(x, yCentro, z);
        glRotatef(rotacaoBules, 0.0f, 1.0f, 0.0f);
        glColor3f(r, g, b);
        glutSolidTeapot(TAMANHO_BULE);
    glPopMatrix();
}

// Auxiliares do modelo do PlayStation 1 (unidades em mm, escala aplicada depois)
static void PS1Bloco(GLfloat cx, GLfloat y, GLfloat cz,
                     GLfloat l, GLfloat h, GLfloat p,
                     GLfloat r, GLfloat g, GLfloat b) {
    glPushMatrix();
        glTranslatef(cx, y, cz);
        glColor3f(r, g, b);
        DesenhaParalelepipedo(l, h, p);
    glPopMatrix();
}

// Cilindro com eixo vertical (Y) e base em y
static void PS1Cilindro(GLfloat cx, GLfloat y, GLfloat cz,
                        GLfloat raio, GLfloat h,
                        GLfloat r, GLfloat g, GLfloat b) {
    glPushMatrix();
        glTranslatef(cx, y, cz);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glColor3f(r, g, b);
        {
            GLUquadric *q = gluNewQuadric();
            gluCylinder(q, raio, raio, h, 24, 1);
            glPushMatrix();
                glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
                gluDisk(q, 0.0, raio, 24, 1);       // tampa inferior
            glPopMatrix();
            glTranslatef(0.0f, 0.0f, h);
            gluDisk(q, 0.0, raio, 24, 1);           // tampa superior
            gluDeleteQuadric(q);
        }
    glPopMatrix();
}

// PlayStation 1 (SCPH-1001) montado com blocos, cilindros e esferas.
// Frente do console voltada para +Z.
void DesenhaPS1(GLfloat x, GLfloat yTopoPilastra, GLfloat z) {
    const GLfloat escala = SUPORTE_LARGURA / 270.0f;
    const GLfloat yBase = 8.0f;   // altura dos pés
    const GLfloat yTopo = yBase + 40.0f;
    int i;

    // Suporte da pilastra
    glPushMatrix();
        glTranslatef(x, yTopoPilastra, z);
        glColor3f(0.30f, 0.30f, 0.34f);
        DesenhaParalelepipedo(SUPORTE_LARGURA + 2.0f, SUPORTE_ALTURA, SUPORTE_LARGURA);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(x, yTopoPilastra + SUPORTE_ALTURA, z);
        glRotatef(rotacaoBules, 0.0f, 1.0f, 0.0f);
        glScalef(escala, escala, escala);

        // Pés (cilindros)
        for (i = 0; i < 4; i++) {
            PS1Cilindro((i & 1) ? 110.0f : -110.0f, 0.0f, (i & 2) ? 70.0f : -70.0f,
                        9.0f, yBase, 0.15f, 0.15f, 0.17f);
        }

        // Corpo principal cinza
        PS1Bloco(0.0f, yBase, 0.0f, 270.0f, 40.0f, 188.0f, 0.66f, 0.66f, 0.68f);

        // Friso escuro na junção do corpo
        PS1Bloco(0.0f, yBase + 24.0f, 0.0f, 272.0f, 3.0f, 190.0f, 0.38f, 0.38f, 0.40f);

        // Região elevada da tampa do CD (lado esquerdo)
        PS1Bloco(-45.0f, yTopo, 0.0f, 175.0f, 6.0f, 188.0f, 0.70f, 0.70f, 0.72f);

        // Tampa circular: base cilíndrica + domo (esfera achatada) + eixo central
        PS1Cilindro(-45.0f, yTopo + 6.0f, 0.0f, 70.0f, 6.0f, 0.60f, 0.60f, 0.63f);
        glPushMatrix();
            glTranslatef(-45.0f, yTopo + 12.0f, 0.0f);
            glScalef(1.0f, 0.12f, 1.0f);
            glColor3f(0.72f, 0.72f, 0.75f);
            glutSolidSphere(66.0f, 28, 14);
        glPopMatrix();
        PS1Cilindro(-45.0f, yTopo + 17.0f, 0.0f, 9.0f, 4.0f, 0.25f, 0.25f, 0.28f);

        // Lado direito: placa dos botões
        PS1Bloco(95.0f, yTopo, 0.0f, 80.0f, 2.0f, 188.0f, 0.58f, 0.58f, 0.60f);

        // Botões superiores (Open, Reset, Power)
        PS1Bloco(88.0f, yTopo + 2.0f, 62.0f, 38.0f, 7.0f, 18.0f, 0.50f, 0.50f, 0.53f);  // Open
        PS1Bloco(88.0f, yTopo + 2.0f, 30.0f, 38.0f, 7.0f, 18.0f, 0.50f, 0.50f, 0.53f);  // Reset
        PS1Bloco(88.0f, yTopo + 2.0f, -2.0f, 38.0f, 7.0f, 18.0f, 0.50f, 0.50f, 0.53f);  // Power

        // LED verde (esfera) e sensor
        glPushMatrix();
            glTranslatef(112.0f, yTopo + 3.0f, -40.0f);
            glColor3f(0.1f, 0.9f, 0.2f);
            glutSolidSphere(5.0f, 12, 12);
        glPopMatrix();

        // Frente: 2 portas de controle e 2 slots de memory card
        for (i = 0; i < 2; i++) {
            GLfloat px = 20.0f + i * 62.0f;
            PS1Bloco(px, yBase + 6.0f, 94.0f, 48.0f, 16.0f, 3.0f, 0.12f, 0.12f, 0.14f);   // controle
            PS1Bloco(px, yBase + 9.0f, 95.0f, 34.0f, 6.0f, 2.0f, 0.03f, 0.03f, 0.04f);
        }
        for (i = 0; i < 2; i++) {
            PS1Bloco(-95.0f + i * 55.0f, yBase + 8.0f, 94.0f, 44.0f, 8.0f, 3.0f, 0.12f, 0.12f, 0.14f); // memory card
        }

        // Grade de ventilação traseira
        for (i = 0; i < 5; i++) {
            PS1Bloco(-80.0f + i * 40.0f, yBase + 12.0f, -94.0f, 24.0f, 14.0f, 2.0f, 0.15f, 0.15f, 0.17f);
        }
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
    DefineEstadoSpots(0);

    DefineEstadoSpots(1);
    for (i = 0; i < 3; i++) {
        PosicionaSpotsPilastra(posX[i], PILASTRA_ALTURA_TOTAL, posZ);
        DesenhaPilastra(posX[i], posZ);
        if (i == 0) {
            DesenhaPS1(posX[i], PILASTRA_ALTURA_TOTAL, posZ);
        } else {
            DesenhaBule(posX[i], PILASTRA_ALTURA_TOTAL, posZ,
                        coresBules[i][0], coresBules[i][1], coresBules[i][2]);
        }
    }
    DefineEstadoSpots(0);
    for (i = 0; i < 3; i++) {
        DesenhaFeixesSpot(posX[i], PILASTRA_ALTURA_TOTAL, posZ);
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
