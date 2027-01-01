#include <GL/freeglut.h>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include "camera.h"

static float camX, camY = 1.7f, camZ, yaw = 90, pitch = -10;
static const float D = 3.14159265f / 180;
static bool keys[256], arrows[4], riding;   
static float jumpY, jumpV;
static int lastX, lastY, downX, downY, lastTime;
static float target[3];
static CameraHooks H;

static void keyDown(unsigned char k, int, int) {
    if (k == 27) exit(0);
    keys[std::tolower(k)] = true;
    if (k == ' ' && !riding && jumpY <= 0) jumpV = 5;   
    H.key((unsigned char)std::tolower(k));
}
static void keyUp(unsigned char k, int, int) { keys[std::tolower(k)] = false; }

static void setArrow(int k, bool down) {
    if (k == GLUT_KEY_UP) arrows[0] = down;
    if (k == GLUT_KEY_DOWN) arrows[1] = down;
    if (k == GLUT_KEY_LEFT) arrows[2] = down;
    if (k == GLUT_KEY_RIGHT) arrows[3] = down;
}
static void specialDown(int k, int, int) { setArrow(k, true); }
static void specialUp(int k, int, int) { setArrow(k, false); }

static void mouseButton(int b, int state, int x, int y) {
    if (b != GLUT_LEFT_BUTTON) return;
    if (state == GLUT_DOWN) { lastX = downX = x; lastY = downY = y; }
    else if (abs(x - downX) + abs(y - downY) < 6) H.click(x, y); 
}
static void mouseMotion(int x, int y) {
    yaw += (x - lastX) * 0.3f;
    pitch = fmaxf(-60, fminf(60, pitch - (y - lastY) * 0.3f));
    lastX = x; lastY = y;
}
static void update(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = fminf((now - lastTime) / 1000.0f, 0.05f);
    lastTime = now;
    float f = (float)(keys['w'] || arrows[0]) - (keys['s'] || arrows[1]);
    float r = (float)keys['d'] - keys['a'];
    float turn = (float)arrows[3] - arrows[2];
    if (!riding) {
        yaw += turn * 90 * dt;                                 
        pitch += ((float)keys['r'] - keys['v']) * 60 * dt;     
        pitch = fmaxf(-60, fminf(60, pitch));
    }
    riding = H.ride(dt, f, fmaxf(-1, fminf(1, r + turn)), target);
    if (!riding && (f || r)) {
        float step = 5 * dt / std::sqrt(f * f + r * r);
        float c = cosf(yaw * D), s = sinf(yaw * D);
        float nx = camX + (c * f - s * r) * step, nz = camZ + (s * f + c * r) * step;
        if (!H.blocked(nx, camZ)) camX = nx;   
        if (!H.blocked(camX, nz)) camZ = nz;
    }
    if (riding) { camX = target[0]; camZ = target[2]; }
    else camY += (H.ground(camX, camZ) + 1.7f - camY) * fminf(1, dt * 12);
    jumpV -= 14 * dt;                       
    jumpY += jumpV * dt;
    if (jumpY <= 0 || riding) jumpY = jumpV = 0;
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}
void initCamera(const CameraHooks& hooks) {
    H = hooks;
    glutIgnoreKeyRepeat(1);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, update, 0);
}
void setCameraView(float x, float z, float y, float p) { camX = x; camZ = z; yaw = y; pitch = p; }
void getCameraPos(float& x, float& z) { x = camX; z = camZ; }
void applyCamera() {
    float dx = cosf(yaw * D) * cosf(pitch * D), dy = sinf(pitch * D), dz = sinf(yaw * D) * cosf(pitch * D);
    if (riding)    
        gluLookAt(target[0] - dx * 11, target[1] + 3 - dy * 8, target[2] - dz * 11,
                  target[0], target[1] + 1, target[2], 0, 1, 0);
    else
        gluLookAt(camX, camY + jumpY, camZ, camX + dx, camY + jumpY + dy, camZ + dz, 0, 1, 0);
}
