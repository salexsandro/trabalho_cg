#include <GL/glut.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gltf_loader.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifndef GL_LIGHT_MODEL_COLOR_CONTROL
#define GL_LIGHT_MODEL_COLOR_CONTROL 0x81F8
#endif
#ifndef GL_SEPARATE_SPECULAR_COLOR
#define GL_SEPARATE_SPECULAR_COLOR 0x81FA
#endif

// Dimensões da sala
#define SALA_MEIA_LARGURA 150.0f
#define SALA_ALTURA       160.0f
#define SALA_Z_FUNDO     -120.0f
#define SALA_Z_FRENTE     160.0f

// Dimensões das pilastras
#define BASE_LARGURA       60.0f
#define BASE_ALTURA        14.0f
#define BASE_PROFUNDIDADE  60.0f

#define COLUNA_LARGURA       48.0f
#define COLUNA_ALTURA        58.0f
#define COLUNA_PROFUNDIDADE  48.0f

#define PILASTRA_ALTURA_TOTAL (BASE_ALTURA + COLUNA_ALTURA)
#define TAMANHO_CONSOLE       25.0f

// Suporte central elevado sob cada console
#define SUPORTE_LARGURA       14.0f
#define SUPORTE_ALTURA        11.0f
#define SUPORTE_TOPO_LARGURA   9.0f
#define SUPORTE_TOPO_ALTURA    3.0f
#define SUPORTE_ALTURA_TOTAL  (SUPORTE_ALTURA + SUPORTE_TOPO_ALTURA)

#define SPOT_OFFSET        19.0f
#define SPOT_BASE_LARGURA  4.2f
#define SPOT_BASE_ALTURA   1.4f
#define SPOT_LUZ_LARGURA   2.6f
#define SPOT_LUZ_ALTURA    0.5f

#define NUM_CONSOLES 3

static const char *CAMINHOS_CONSOLES[NUM_CONSOLES] = {
    "models/playstation_one/scene.gltf",
    "models/gameboy_advance/scene.gltf",
    "models/nintendo_switch/scene.gltf"
};

static GltfModel modelosConsoles[NUM_CONSOLES];
static int modelosCarregados = 0;

static const GLfloat SPOT_CANTOS[4][2] = {
    {-SPOT_OFFSET, -SPOT_OFFSET},
    { SPOT_OFFSET, -SPOT_OFFSET},
    {-SPOT_OFFSET,  SPOT_OFFSET},
    { SPOT_OFFSET,  SPOT_OFFSET}
};

GLdouble obsX = 0.0, obsY = 100.0, obsZ = 240.0;
GLdouble camYaw = -90.0;    // graus (0 = +X, -90 = -Z)
GLdouble camPitch = -6.5;   // graus (limitado entre -85 e +85)
GLdouble camFov = 45.0;     // zoom via FOV (15 a 90 graus)
GLfloat fAspect = 800.0f / 600.0f;
GLfloat rotacaoBules = 0.0f;

#define TARGET_FPS 60.0
#define FRAME_MS   (1000.0 / TARGET_FPS)

static int janelaLargura = 800;
static int janelaAltura = 600;
static int quadrosContados = 0;
static int tempoUltimoFPS = 0;
static GLfloat fpsAtual = 0.0f;
static double proximoQuadroMs = 0.0;
static int tempoUltimoUpdateMs = 0;

static int mouseArrastando = 0;
static int mouseUltX = 0, mouseUltY = 0;

// Estados exigidos pelo enunciado (projeção, sombreamento, iluminação e animação)
static int modoProjecao = 0;     // 0 = Perspectiva (P), 1 = Ortográfica (O)
static int modoSmooth = 1;       // 1 = Smooth Shading (G), 0 = Flat Shading (F)
static int iluminacaoAtiva = 1;  // 1 = Ligada, 0 = Desligada (L)
static int animacaoAtiva = 1;    // 1 = Ativa, 0 = Pausada (Espaço)

void DefineMaterial(GLfloat specR, GLfloat specG, GLfloat specB, GLint shininess) {
    GLfloat spec[] = {specR, specG, specB, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMateriali(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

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
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);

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
        glLightf(luz, GL_SPOT_CUTOFF, 30.0f);
        glLightf(luz, GL_SPOT_EXPONENT, 12.0f);
        glLightf(luz, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(luz, GL_LINEAR_ATTENUATION, 0.002f);
        glLightf(luz, GL_QUADRATIC_ATTENUATION, 0.00003f);
    }
}

void EspecificaParametrosVisualizacao(void);

void CalculaDirecaoCamera(GLdouble *dx, GLdouble *dy, GLdouble *dz) {
    GLdouble radYaw = camYaw * M_PI / 180.0;
    GLdouble radPitch = camPitch * M_PI / 180.0;
    *dx = cos(radPitch) * cos(radYaw);
    *dy = sin(radPitch);
    *dz = cos(radPitch) * sin(radYaw);
}

void Inicializa(void) {
    glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    modoProjecao = 0;
    modoSmooth = 1;
    iluminacaoAtiva = 1;
    animacaoAtiva = 1;
    glShadeModel(GL_SMOOTH);

    ConfiguraIluminacao();

    obsX = 0.0;
    obsY = 100.0;
    obsZ = 240.0;
    camYaw = -90.0;
    camPitch = -6.5;
    camFov = 45.0;
    rotacaoBules = 0.0f;
    EspecificaParametrosVisualizacao();
}

void PosicionaObservador(void) {
    GLdouble dx, dy, dz;
    CalculaDirecaoCamera(&dx, &dy, &dz);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(obsX, obsY, obsZ,
              obsX + dx, obsY + dy, obsZ + dz,
              0.0, 1.0, 0.0);
}

void EspecificaParametrosVisualizacao(void) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (modoProjecao == 0) {
        gluPerspective(camFov, fAspect, 1.0, 1500.0);
    } else {
        GLdouble meiaAltura = 135.0 * (camFov / 45.0);
        GLdouble meiaLargura = meiaAltura * fAspect;
        glOrtho(-meiaLargura, meiaLargura, -meiaAltura, meiaAltura, -1000.0, 1500.0);
    }
    PosicionaObservador();
}

void Redimensiona(int w, int h) {
    if (h == 0) h = 1;

    janelaLargura = w;
    janelaAltura = h;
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
        if (iluminacaoAtiva) glEnable(GL_LIGHTING);
    glPopMatrix();
}

void DesenhaSala(void) {
    GLfloat x = SALA_MEIA_LARGURA;
    GLfloat h = SALA_ALTURA;
    GLfloat zf = SALA_Z_FUNDO;
    GLfloat zp = SALA_Z_FRENTE;

    // Material fosco para piso, paredes e teto
    DefineMaterial(0.10f, 0.10f, 0.10f, 8);

    glBegin(GL_QUADS);
        // Chao
        glColor3f(0.68f, 0.64f, 0.58f);
        glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-x, 0.0f, zp);
        glVertex3f( x, 0.0f, zp);
        glVertex3f( x, 0.0f, zf);
        glVertex3f(-x, 0.0f, zf);

        // Teto (oculto na projeção ortográfica para não obstruir o topo da parede do fundo)
        if (modoProjecao == 0) {
            glColor3f(0.92f, 0.92f, 0.90f);
            glNormal3f(0.0f, -1.0f, 0.0f);
            glVertex3f(-x, h, zf);
            glVertex3f( x, h, zf);
            glVertex3f( x, h, zp);
            glVertex3f(-x, h, zp);
        }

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
    if (iluminacaoAtiva) glEnable(GL_LIGHTING);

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
    GLfloat yAlvoBaseConsole = yTopo + SUPORTE_ALTURA_TOTAL;
    GLfloat dy = yAlvoBaseConsole - yLuz;
    int i;

    for (i = 0; i < 4; i++) {
        GLfloat _x = SPOT_CANTOS[i][0];
        GLfloat _z = SPOT_CANTOS[i][1];
        GLfloat pos[] = {x + _x, yLuz, z + _z, 1.0f};
        GLfloat dir[] = {-_x, dy, -_z};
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

// Desenha os 4 feixes cônicos focais subindo dos cantos da pilastra até a parte de baixo do console
void DesenhaFeixesSpot(GLfloat x, GLfloat yTopo, GLfloat z) {
    GLfloat yLuz = yTopo + SPOT_BASE_ALTURA + SPOT_LUZ_ALTURA;
    GLfloat yTopoFeixe = yTopo + SUPORTE_ALTURA_TOTAL + 0.5f;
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
        GLfloat x1 = x + dx * 0.22f;
        GLfloat z1 = z + dz * 0.22f;

        DesenhaTroncoConeFeixe(x0, yLuz, z0, x1, yTopoFeixe, z1, 1.15f, 3.8f);
        DesenhaTroncoConeFeixe(x0, yLuz, z0, x1, yTopoFeixe, z1, 0.60f, 1.9f);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (iluminacaoAtiva) glEnable(GL_LIGHTING);
}

// desenha uma pilastra (base + coluna + 4 bases luminosas spot)
void DesenhaPilastra(GLfloat x, GLfloat z) {
    // Material de pedra/mármore para o pedestal
    DefineMaterial(0.40f, 0.40f, 0.42f, 32);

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

void CarregaModelosConsoles(void) {
    int i;
    if (modelosCarregados) return;

    for (i = 0; i < NUM_CONSOLES; i++) {
        if (!gltf_load_model(CAMINHOS_CONSOLES[i], &modelosConsoles[i])) {
            fprintf(stderr, "Erro ao carregar modelo '%s'\n", CAMINHOS_CONSOLES[i]);
        }
    }
    modelosCarregados = 1;
}

void LiberaModelosConsoles(void) {
    int i;
    if (!modelosCarregados) return;

    for (i = 0; i < NUM_CONSOLES; i++) {
        gltf_free_model(&modelosConsoles[i]);
    }
    modelosCarregados = 0;
}

void DesenhaSuporteConsole(GLfloat x, GLfloat yTopoPilastra, GLfloat z) {
    glPushMatrix();
        glTranslatef(x, yTopoPilastra, z);
        // Base escura acetinada do suporte
        DefineMaterial(0.35f, 0.35f, 0.38f, 36);
        glColor3f(0.28f, 0.28f, 0.32f);
        DesenhaParalelepipedo(SUPORTE_LARGURA, SUPORTE_ALTURA, SUPORTE_LARGURA);
        glTranslatef(0.0f, SUPORTE_ALTURA, 0.0f);
        // Topo metálico dourado de alto brilho
        DefineMaterial(0.85f, 0.78f, 0.55f, 96);
        glColor3f(0.58f, 0.52f, 0.34f);
        DesenhaParalelepipedo(SUPORTE_TOPO_LARGURA, SUPORTE_TOPO_ALTURA, SUPORTE_TOPO_LARGURA);
    glPopMatrix();
}

void DesenhaConsoleGLTF(const GltfModel *modelo, GLfloat x, GLfloat yTopoPilastra, GLfloat z) {
    GLfloat sizeX, sizeY, sizeZ, maxDim, escala;
    GLfloat cx, cz, minY;

    DesenhaSuporteConsole(x, yTopoPilastra, z);

    if (!modelo || !modelo->loaded) return;

    // Material plástico polido/acetinado para os consoles
    DefineMaterial(0.65f, 0.65f, 0.68f, 64);

    sizeX = modelo->bbox_max[0] - modelo->bbox_min[0];
    sizeY = modelo->bbox_max[1] - modelo->bbox_min[1];
    sizeZ = modelo->bbox_max[2] - modelo->bbox_min[2];

    maxDim = sizeX;
    if (sizeY > maxDim) maxDim = sizeY;
    if (sizeZ > maxDim) maxDim = sizeZ;
    if (maxDim < 1e-6f) maxDim = 1.0f;

    escala = TAMANHO_CONSOLE / maxDim;
    cx = 0.5f * (modelo->bbox_min[0] + modelo->bbox_max[0]);
    cz = 0.5f * (modelo->bbox_min[2] + modelo->bbox_max[2]);
    minY = modelo->bbox_min[1];

    glPushMatrix();
        glTranslatef(x, yTopoPilastra + SUPORTE_ALTURA_TOTAL, z);
        glRotatef(rotacaoBules, 0.0f, 1.0f, 0.0f);
        glScalef(escala, escala, escala);
        glTranslatef(-cx, -minY, -cz);
        gltf_draw_model(modelo);
    glPopMatrix();
}

void AtualizaFPS(void) {
    int agora = glutGet(GLUT_ELAPSED_TIME);
    if (tempoUltimoFPS == 0) {
        tempoUltimoFPS = agora;
    }
    quadrosContados++;
    if (agora - tempoUltimoFPS >= 250) {
        char titulo[64];
        fpsAtual = (GLfloat)quadrosContados * 1000.0f / (GLfloat)(agora - tempoUltimoFPS);
        quadrosContados = 0;
        tempoUltimoFPS = agora;
        snprintf(titulo, sizeof(titulo), "Museu dos Consoles - %.1f FPS", fpsAtual);
        glutSetWindowTitle(titulo);
    }
}

void DesenhaHUDFPS(void) {
    char texto[128];
    const char *c;
    GLfloat x = 14.0f;
    GLfloat y = (GLfloat)janelaAltura - 26.0f;

    snprintf(texto, sizeof(texto),
             "FPS: %.1f | Proj: %s | Shade: %s | Luz: %s | Anim: %s",
             fpsAtual,
             modoProjecao == 0 ? "Persp" : "Orto",
             modoSmooth ? "Smooth" : "Flat",
             iluminacaoAtiva ? "ON" : "OFF",
             animacaoAtiva ? "ON" : "OFF");

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)janelaLargura, 0.0, (GLdouble)janelaAltura);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);

    // Fundo translúcido atrás do HUD
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.06f, 0.09f, 0.72f);
    glBegin(GL_QUADS);
        glVertex2f(x - 8.0f,   y - 8.0f);
        glVertex2f(x + 415.0f, y - 8.0f);
        glVertex2f(x + 415.0f, y + 18.0f);
        glVertex2f(x - 8.0f,   y + 18.0f);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(0.95f, 0.96f, 0.72f);
    glRasterPos2f(x, y);
    for (c = texto; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }

    glEnable(GL_DEPTH_TEST);
    if (iluminacaoAtiva) glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void DesenhaCena(void) {
    GLfloat posX[NUM_CONSOLES] = {-85.0f, 0.0f, 85.0f};
    GLfloat posZ = -35.0f;
    int i;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    PosicionaObservador();

    if (iluminacaoAtiva) {
        GLfloat posicaoLuz[] = {0.0f, 130.0f, 110.0f, 1.0f};
        glEnable(GL_LIGHTING);
        glLightfv(GL_LIGHT0, GL_POSITION, posicaoLuz);
    } else {
        glDisable(GL_LIGHTING);
    }

    DesenhaSala();
    DefineEstadoSpots(0);

    DefineEstadoSpots(iluminacaoAtiva);
    for (i = 0; i < NUM_CONSOLES; i++) {
        if (iluminacaoAtiva) {
            PosicionaSpotsPilastra(posX[i], PILASTRA_ALTURA_TOTAL, posZ);
        }
        DesenhaPilastra(posX[i], posZ);
        DesenhaConsoleGLTF(&modelosConsoles[i], posX[i], PILASTRA_ALTURA_TOTAL, posZ);
    }
    DefineEstadoSpots(0);
    if (iluminacaoAtiva) {
        for (i = 0; i < NUM_CONSOLES; i++) {
            DesenhaFeixesSpot(posX[i], PILASTRA_ALTURA_TOTAL, posZ);
        }
    }

    AtualizaFPS();
    DesenhaHUDFPS();

    glutSwapBuffers();
}

// Loop de atualização cravado em 60 FPS
void AnimaConsoles(int valor) {
    int agora = glutGet(GLUT_ELAPSED_TIME);
    GLfloat dt;
    int espera;
    (void)valor;

    if (tempoUltimoUpdateMs == 0) {
        tempoUltimoUpdateMs = agora;
        proximoQuadroMs = (double)agora;
    }

    dt = (GLfloat)(agora - tempoUltimoUpdateMs) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    tempoUltimoUpdateMs = agora;

    if (animacaoAtiva) {
        rotacaoBules += 60.0f * dt;
        if (rotacaoBules >= 360.0f) rotacaoBules -= 360.0f;
    }

    glutPostRedisplay();

    proximoQuadroMs += FRAME_MS;
    espera = (int)ceil(proximoQuadroMs - (double)agora);
    if (espera < 1) {
        proximoQuadroMs = (double)agora;
        espera = 1;
    }
    glutTimerFunc((unsigned int)espera, AnimaConsoles, 0);
}

void AjustaZoomCamera(GLdouble deltaFov) {
    camFov += deltaFov;
    if (camFov < 15.0) camFov = 15.0;
    if (camFov > 90.0) camFov = 90.0;
    EspecificaParametrosVisualizacao();
}

void RotacionaCamera(GLdouble deltaYaw, GLdouble deltaPitch) {
    camYaw += deltaYaw;
    camPitch += deltaPitch;
    if (camPitch > 85.0) camPitch = 85.0;
    if (camPitch < -85.0) camPitch = -85.0;
}

void GerenciaTeclado(unsigned char key, int x, int y) {
    const GLdouble passo = 8.0;
    GLdouble dx, dy, dz;
    GLdouble radYaw = camYaw * M_PI / 180.0;
    GLdouble dirDireitaX = -sin(radYaw);
    GLdouble dirDireitaZ =  cos(radYaw);
    (void)x;
    (void)y;

    CalculaDirecaoCamera(&dx, &dy, &dz);

    switch (key) {
        case 'w':
        case 'W':
            obsX += dx * passo;
            obsY += dy * passo;
            obsZ += dz * passo;
            break;
        case 's':
        case 'S':
            obsX -= dx * passo;
            obsY -= dy * passo;
            obsZ -= dz * passo;
            break;
        case 'a':
        case 'A':
            obsX -= dirDireitaX * passo;
            obsZ -= dirDireitaZ * passo;
            break;
        case 'd':
        case 'D':
            obsX += dirDireitaX * passo;
            obsZ += dirDireitaZ * passo;
            break;
        case 'e':
        case 'E':
            obsY += passo;
            break;
        case 'q':
        case 'Q':
        case 'c':
        case 'C':
            obsY -= passo;
            break;
        case 'p':
        case 'P':
            modoProjecao = 0;
            EspecificaParametrosVisualizacao();
            break;
        case 'o':
        case 'O':
            modoProjecao = 1;
            EspecificaParametrosVisualizacao();
            break;
        case 'f':
        case 'F':
            modoSmooth = 0;
            glShadeModel(GL_FLAT);
            break;
        case 'g':
        case 'G':
            modoSmooth = 1;
            glShadeModel(GL_SMOOTH);
            break;
        case 'l':
        case 'L':
            iluminacaoAtiva = !iluminacaoAtiva;
            break;
        case ' ':
            animacaoAtiva = !animacaoAtiva;
            break;
        case '+':
        case '=':
            AjustaZoomCamera(-3.0);
            break;
        case '-':
        case '_':
            AjustaZoomCamera(3.0);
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
}

void teclasEspeciais(int key, int x, int y) {
    const GLdouble passoRot = 3.0;
    (void)x;
    (void)y;

    switch (key) {
        case GLUT_KEY_LEFT:
            RotacionaCamera(-passoRot, 0.0);
            break;
        case GLUT_KEY_RIGHT:
            RotacionaCamera(passoRot, 0.0);
            break;
        case GLUT_KEY_UP:
            RotacionaCamera(0.0, passoRot);
            break;
        case GLUT_KEY_DOWN:
            RotacionaCamera(0.0, -passoRot);
            break;
        case GLUT_KEY_PAGE_UP:
        case GLUT_KEY_HOME:
            AjustaZoomCamera(-3.0);
            break;
        case GLUT_KEY_PAGE_DOWN:
        case GLUT_KEY_END:
            AjustaZoomCamera(3.0);
            break;
    }
}

void GerenciaMouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            mouseArrastando = 1;
            mouseUltX = x;
            mouseUltY = y;
        } else {
            mouseArrastando = 0;
        }
    } else if (button == 3 && state == GLUT_DOWN) { // Scroll para cima (zoom in)
        AjustaZoomCamera(-3.0);
    } else if (button == 4 && state == GLUT_DOWN) { // Scroll para baixo (zoom out)
        AjustaZoomCamera(3.0);
    }
}

void GerenciaMovimentoMouse(int x, int y) {
    if (!mouseArrastando) return;
    {
        int dx = x - mouseUltX;
        int dy = y - mouseUltY;
        mouseUltX = x;
        mouseUltY = y;
        RotacionaCamera(dx * 0.25, -dy * 0.25);
    }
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
    glutMouseFunc(GerenciaMouse);
    glutMotionFunc(GerenciaMovimentoMouse);
    glutTimerFunc(16, AnimaConsoles, 0);

    Inicializa();
    CarregaModelosConsoles();
    atexit(LiberaModelosConsoles);
    glutMainLoop();

    return 0;
}
