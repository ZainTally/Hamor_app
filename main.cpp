#include <GL/freeglut.h>
#include "Environment/seafloor.h"
#include "Core/camera.h"
#include "Areas/port.h"
#include "Areas/houses.h"

static Port port;
static Houses houses;
static float seaTime = 0;
static int W = 1200, H = 800;

static void onKey(unsigned char k) {
    float x, z;
    getCameraPos(x, z);
    if (k == 'e') houses.toggleNearest(x, z);
    if (k != 'f') return;
    if (port.toggleRide(x, z)) setCameraView(x, z, 90, -10);
}
static void onClick(int x, int y) { port.click(x, y); houses.click(x, y); }
static bool isBlocked(float x, float z) { return port.blocked(x, z) || houses.blocked(x, z); }
static float groundY(float x, float z) { return port.ground(x, z); }
static bool onRide(float dt, float f, float t, float target[3]) {
    port.update(dt);
    houses.update(dt);
    seaTime += dt;
    return port.ride(dt, f, t, target);
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();

    GLfloat sun[] = {0.3f, 1, -0.5f, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, sun);
    drawBaseSeafloor();
    port.draw();
    houses.draw();
    drawSea(seaTime);

    
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glColor3f(1, 1, 1);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glRasterPos2i(12, H - 24);
    glutBitmapString(GLUT_BITMAP_HELVETICA_18, (const unsigned char*)(port.isRiding()
        ? "W/S move  A/D turn  F leave (near dock)"
        : "Arrows walk/turn  R/V look  E open house door  Space jump  F board ship (when close)"));
    glPopAttrib();
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glutSwapBuffers();
}
static void reshape(int w, int h) {
    W = w; H = h ? h : 1;
    glViewport(0, 0, W, H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60, (double)W / H, 0.1, 300);
    glMatrixMode(GL_MODELVIEW);
}
static void init() {
    GLfloat water[] = {0.35f, 0.72f, 0.85f, 1};
    GLfloat sunCol[] = {0.75f, 0.75f, 0.7f, 1}, amb[] = {0.38f, 0.44f, 0.5f, 1};
    glClearColor(water[0], water[1], water[2], 1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunCol);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_FOG);                      
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 40);
    glFogf(GL_FOG_END, 160);
    glFogfv(GL_FOG_COLOR, water);
    initSeafloor();
    port.init();
    houses.init();
    initCamera({onKey, onClick, isBlocked, groundY, onRide});
    setCameraView(8, 8, -90, -8);   
}
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(W, H);
    glutCreateWindow("Hamor World");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMainLoop();
    return 0;
}
