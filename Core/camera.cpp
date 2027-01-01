#include <GL/freeglut.h>
#include <cmath>
#include <cctype>
#include "camera.h"

static float cameraX = 0.0f, cameraY = 1.7f, cameraZ = 10.0f;
static float yaw = -90.0f, pitch = 0.0f;

static const float MOVE_SPEED = 5.0f;
static const float DEG2RAD = 3.14159265f / 180.0f;

static bool keys[256] = { false };
static bool dragging = false;
static int lastX = 0, lastY = 0;
static int lastTime = 0;

static void keyDown(unsigned char key, int, int)
{
    keys[std::tolower(key)] = true;
}

static void keyUp(unsigned char key, int, int)
{
    keys[std::tolower(key)] = false;
}

static void mouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON)
    {
        dragging = (state == GLUT_DOWN);
        lastX = x;
        lastY = y;
    }
}

static void mouseMotion(int x, int y)
{
    if (!dragging) return;

    yaw   += (x - lastX) * 0.3f;
    pitch -= (y - lastY) * 0.3f;

    if (pitch > 60.0f)  pitch = 60.0f;
    if (pitch < -60.0f) pitch = -60.0f;

    lastX = x;
    lastY = y;
    glutPostRedisplay();
}

static void updateCamera(int)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f;
    lastTime = now;
    if (dt > 0.05f) dt = 0.05f;

    float forward = (float)keys['w'] - (float)keys['s'];
    float right   = (float)keys['d'] - (float)keys['a'];
    float length  = std::sqrt(forward * forward + right * right);

    if (length > 0.0f)
    {
        float step = MOVE_SPEED * dt / length;
        float c = std::cos(yaw * DEG2RAD);
        float s = std::sin(yaw * DEG2RAD);

        // Y ثابت
        cameraX += (c * forward - s * right) * step;
        cameraZ += (s * forward + c * right) * step;
        glutPostRedisplay();
    }

    glutTimerFunc(16, updateCamera, 0);
}

void initCamera()
{
    glutIgnoreKeyRepeat(1);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);

    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, updateCamera, 0);
}

void applyCamera()
{
    float yawRad = yaw * DEG2RAD, pitchRad = pitch * DEG2RAD;

    gluLookAt(cameraX, cameraY, cameraZ,
              cameraX + std::cos(yawRad) * std::cos(pitchRad),
              cameraY + std::sin(pitchRad),
              cameraZ + std::sin(yawRad) * std::cos(pitchRad),
              0.0f, 1.0f, 0.0f);
}