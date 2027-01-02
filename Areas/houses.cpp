#include <cmath>
#include <cstdlib>
#include "houses.h"


static const float POS[4][2] = {{15, -16}, {24.5f, -16}, {34, -16}, {43, -16}};
static const float RAD[4]    = {3.2f, 3.3f, 3.0f, 3.2f};
static const float DOOR_Z[4] = {3.52f, 3.45f, 3.22f, 3.52f};   

static constexpr float PI = 3.14159265f;

static void ball(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidSphere(1, 24, 18);
    glPopMatrix();
}

static void tube(float x, float y, float z, float r0, float r1, float h) {
    GLUquadric* q = gluNewQuadric();
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(-90, 1, 0, 0);
    gluCylinder(q, r0, r1, h, 24, 4);
    glPopMatrix();
    gluDeleteQuadric(q);
}

static void box(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidCube(1);
    glPopMatrix();
}


static void window3d(float x, float y, float z, float rotY = 0.0f, float tiltX = 0.0f) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0, 1, 0);
    glRotatef(-tiltX, 1, 0, 0);
    glColor3f(0.22f, 0.45f, 0.72f);
    glutSolidTorus(0.10f, 0.40f, 12, 24);
    glColor3f(0.68f, 0.91f, 0.99f);
    ball(0, 0, 0.04f, 0.33f, 0.33f, 0.09f);
    glPopMatrix();
}

static void placeWindow(float rWall, float y, float angleDeg, float tiltX) {
    float rad = angleDeg * PI / 180.0f;
    float rOut = rWall + 0.07f;
    window3d(sinf(rad) * rOut, y, cosf(rad) * rOut, angleDeg, tiltX);
}


static void doorFrame(float zPos, float r, float g, float b) {
    glColor3f(r, g, b);
    
    box(-0.96f, 0.78f, zPos - 0.15f, 0.20f, 1.56f, 0.55f);
    box( 0.96f, 0.78f, zPos - 0.15f, 0.20f, 1.56f, 0.55f);
    
    for (int i = 0; i <= 18; i++) {
        float ang = (180.0f * i / 18.0f) * 0.0174533f;
        float px = cosf(ang) * 0.96f;
        float py = 1.55f + sinf(ang) * 0.85f;
        ball(px, py, zPos - 0.12f, 0.15f, 0.15f, 0.42f);
    }
}


static void room(const float* prof, int n, float h, float wobble = 0.0f, bool hasDoor = true) {
    for (int i = 0; i < n - 1; i++) {
        float y0 = h * i / (n - 1), y1 = h * (i + 1) / (n - 1);
        float yMid = 0.5f * (y0 + y1);
        glBegin(GL_QUADS);
        for (int a = 0; a < 360; a += 6) {
            float aMid = (a + 3 <= 180) ? (a + 3) : (360 - (a + 3));
            float halfAngle = 0.0f;
            if (hasDoor && yMid < 2.38f) {
                if (yMid <= 1.55f) {
                    halfAngle = 18.0f;
                } else {
                    float dy = (yMid - 1.55f) / 0.83f;
                    halfAngle = 18.0f * sqrtf(fmaxf(0.0f, 1.0f - dy * dy));
                }
            }
            if (halfAngle > 1.0f && aMid < halfAngle) continue;

            float t0 = a * .0174533f, t1 = (a + 6) * .0174533f;
            float w0 = 1.0f + wobble * sinf(t0 * 3.0f + i * 0.7f);
            float w1 = 1.0f + wobble * sinf(t1 * 3.0f + i * 0.7f);
            float r0 = prof[i] * w0, r1 = prof[i + 1] * w1;
            float slope = (r0 - r1) / (y1 - y0);
            auto v = [&](float t, float r, float y) {
                glNormal3f(sinf(t), slope, cosf(t));
                glVertex3f(r * sinf(t), y, r * cosf(t));
            };
            v(t0, r0, y0); v(t1, r0, y0); v(t1, r1, y1); v(t0, r1, y1);
        }
        glEnd();
    }
}


static void furniture(float r, float g, float b) {
    glColor3f(r, g, b);              ball(0, .03f, 0, 1.4f, .02f, 1.4f);
    glColor3f(.5f, .3f, .15f);       box(-1.8f, .3f, -.6f, 1.1f, .35f, 2.0f);
    glColor3f(r, g, b);              box(-1.8f, .55f, -.4f, 1.0f, .2f, 1.4f);
    glColor3f(1, 1, 1);              box(-1.8f, .58f, -1.35f, .8f, .2f, .4f);
    glColor3f(.6f, .4f, .2f);        box(1.5f, .8f, -.5f, 1.2f, .1f, .9f);
    box(1.5f, .4f, -.5f, .15f, .8f, .15f);
    box(1.5f, .45f, .5f, .6f, .1f, .6f);  box(1.5f, .9f, .78f, .6f, .9f, .08f);
    box(1.5f, .22f, .5f, .12f, .45f, .12f);
    glColor3f(.9f, .9f, .95f);       ball(1.2f, .92f, -.5f, .2f, .07f, .2f);
    glColor3f(.9f, .2f, .2f);        ball(1.75f, 1.0f, -.4f, .13f, .16f, .13f);
    glColor3f(.5f, .3f, .15f);       box(0, 1.3f, -2.4f, 1.8f, .1f, .4f);
    for (int i = 0; i < 7; i++) {
        glColor3f((i % 3) * .4f + .2f, ((i + 1) % 3) * .35f + .2f, .6f);
        box(-.7f + i * .23f, 1.62f, -2.4f, .16f, .45f + (i % 2) * .1f, .3f);
    }
    glColor3f(.3f, .3f, .3f);        tube(-1.0f, 0, -2.0f, .06f, .06f, 1.5f);
    glColor3f(1, .9f, .45f);         ball(-1.0f, 1.6f, -2.0f, .25f, .22f, .25f);
}


void Houses::buildPineapple() {
    const float p[] = {2.55f, 3.25f, 3.55f, 3.45f, 2.95f, 2.05f, 0.45f};
    glColor3f(0.96f, 0.62f, 0.14f);  room(p, 7, 5.5f, 0.015f, true);

    glColor3f(0.84f, 0.45f, 0.08f);
    for (int row = 1; row <= 4; row++) {
        float y = row * 1.02f;
        float r = p[row] + 0.06f;
        for (int i = 0; i < 16; i++) {
            float ang = (i * 22.5f + (row % 2) * 11.25f);
            if (y < 2.8f && (ang < 28.0f || ang > 332.0f)) continue;
            float rad = ang * 0.0174533f;
            ball(sinf(rad) * r, y, cosf(rad) * r, 0.16f, 0.18f, 0.16f);
        }
    }

    for (int layer = 0; layer < 2; layer++) {
        int count = (layer == 0) ? 9 : 6;
        for (int i = 0; i < count; i++) {
            float ang = i * (360.0f / count) + layer * 20.0f;
            glPushMatrix();
            glTranslatef(0, 5.35f + layer * 0.25f, 0);
            glRotatef(ang, 0, 1, 0);
            glRotatef(layer == 0 ? 28.0f : 12.0f, 0, 0, 1);
            glColor3f(layer == 0 ? 0.14f : 0.22f, 0.68f, 0.24f);
            glScalef(0.32f, 1.35f - layer * 0.15f, 0.12f);
            glutSolidCone(1.0f, 1.8f, 10, 4);
            glPopMatrix();
        }
    }

    glColor3f(0.58f, 0.68f, 0.78f);
    glPushMatrix();
    glTranslatef(3.05f, 3.2f, 0.0f);
    glRotatef(-90.0f, 0, 0, 1);
    tube(0, 0, 0, 0.22f, 0.22f, 0.75f);
    glPopMatrix();
    tube(3.75f, 3.15f, 0.0f, 0.24f, 0.24f, 1.45f);
    ball(3.75f, 4.62f, 0.0f, 0.30f, 0.11f, 0.30f);

    doorFrame(DOOR_Z[0], 0.24f, 0.44f, 0.72f);
    placeWindow(3.40f, 2.95f, -44.0f, 14.0f);
    placeWindow(3.44f, 2.65f,  44.0f, 10.0f);
    furniture(0.95f, 0.68f, 0.18f);
}


void Houses::buildRock() {
    const float p[] = {3.45f, 3.38f, 3.05f, 2.52f, 1.65f, 0.25f};
    glColor3f(0.44f, 0.38f, 0.35f);  room(p, 6, 3.85f, 0.05f, true);

    glColor3f(0.36f, 0.31f, 0.29f);
    const float rockAngles[] = {65.0f, 115.0f, 180.0f, 245.0f, 295.0f};
    for (int i = 0; i < 5; i++) {
        float ang = rockAngles[i] * 0.0174533f;
        ball(sinf(ang) * 3.15f, 0.55f, cosf(ang) * 3.15f, 0.85f, 0.58f, 0.78f);
    }

    glColor3f(0.84f, 0.68f, 0.24f);
    tube(0, 3.80f, 0, 0.07f, 0.07f, 0.85f);
    box(0.15f, 4.60f, 0, 1.15f, 0.12f, 0.10f);
    box(-0.35f, 4.60f, 0, 0.22f, 0.32f, 0.10f);

    doorFrame(DOOR_Z[1], 0.34f, 0.24f, 0.16f);
    placeWindow(2.96f, 1.95f, -46.0f, 28.0f);
    furniture(0.58f, 0.42f, 0.34f);
}


void Houses::buildSpiralShell() {
    const int tiers = 9;
    const float hTotal = 6.6f;
    for (int i = 0; i < tiers; i++) {
        float t0 = (float)i / tiers;
        float t1 = (float)(i + 1) / tiers;
        float r0 = 3.15f * powf(1.0f - t0 * 0.86f, 0.85f);
        float r1 = 3.15f * powf(1.0f - t1 * 0.86f, 0.85f);
        float y0 = hTotal * t0;
        float segH = hTotal / tiers;

        glPushMatrix();
        glTranslatef(sinf(t0 * 4.2f) * 0.28f, y0, cosf(t0 * 4.2f) * 0.12f);
        glRotatef(i * 18.0f, 0, 1, 0);
        glColor3f(0.89f - t0 * 0.16f, 0.69f - t0 * 0.13f, 0.52f - t0 * 0.08f);
        float segProf[2] = {r0, r1};
        room(segProf, 2, segH, 0.03f, (i < 4));

        glColor3f(0.96f, 0.83f, 0.70f);
        ball(0, segH, 0, r1 * 1.05f, 0.14f, r1 * 1.05f);
        glPopMatrix();
    }

    glColor3f(0.75f, 0.54f, 0.39f);
    tube(0.08f, hTotal - 0.1f, 0.05f, 0.52f, 0.02f, 0.95f);

    doorFrame(DOOR_Z[2], 0.42f, 0.24f, 0.15f);
    placeWindow(2.05f, 3.15f, -42.0f, 22.0f);
    placeWindow(1.55f, 4.45f,  38.0f, 22.0f);
    furniture(0.85f, 0.55f, 0.38f);
    glColor3f(1, 1, 0.96f);          ball(1.8f, 1.3f, -1.5f, 0.28f, 0.28f, 0.28f);
}


void Houses::buildTeapot() {
    const float p[] = {2.35f, 3.35f, 3.55f, 3.15f, 2.25f, 1.45f, 1.55f};
    glColor3f(0.78f, 0.61f, 0.45f);  room(p, 7, 4.85f, 0.015f, true);

    glColor3f(0.68f, 0.49f, 0.34f);
    tube(0, 4.80f, 0, 1.62f, 0.48f, 0.95f);
    ball(0, 5.88f, 0, 0.34f, 0.26f, 0.34f);

    glPushMatrix();
    glTranslatef(-3.30f, 2.75f, 0);
    glColor3f(0.68f, 0.49f, 0.34f);
    glutSolidTorus(0.28f, 1.18f, 14, 24);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(3.35f, 2.55f, 0);
    glRotatef(-36.0f, 0, 0, 1);
    glColor3f(0.68f, 0.49f, 0.34f);
    tube(0, -0.75f, 0, 0.56f, 0.28f, 1.95f);
    ball(0, 1.22f, 0, 0.35f, 0.12f, 0.35f);
    glPopMatrix();

    doorFrame(DOOR_Z[3], 0.26f, 0.44f, 0.68f);
    placeWindow(3.40f, 2.55f, -44.0f, 12.0f);
    placeWindow(3.40f, 2.55f,  44.0f, 12.0f);
    furniture(0.32f, 0.56f, 0.72f);
}

void Houses::init() {
    lists = glGenLists(N);
    void (Houses::*build[N])() = {&Houses::buildPineapple, &Houses::buildRock,
                                  &Houses::buildSpiralShell, &Houses::buildTeapot};
    for (int i = 0; i < N; i++) {
        glNewList(lists + i, GL_COMPILE);
        (this->*build[i])();
        glEndList();
    }
}


void Houses::drawDoor(int i) {
    glPushMatrix();
    glTranslatef(-0.88f, 0.0f, DOOR_Z[i] + 0.06f);   
    glRotatef(-angle[i], 0, 1, 0);

   
    glColor3f(0.26f, 0.46f, 0.74f);
    box(0.88f, 0.78f, 0.0f, 1.76f, 1.56f, 0.14f);

   
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 0, 1);
    glVertex3f(0.88f, 1.55f, 0.07f);
    for (int s = 0; s <= 24; s++) {
        float ang = (180.0f * s / 24.0f) * 0.0174533f;
        glVertex3f(0.88f + cosf(ang) * 0.88f, 1.55f + sinf(ang) * 0.84f, 0.07f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 0, -1);
    glVertex3f(0.88f, 1.55f, -0.07f);
    for (int s = 24; s >= 0; s--) {
        float ang = (180.0f * s / 24.0f) * 0.0174533f;
        glVertex3f(0.88f + cosf(ang) * 0.88f, 1.55f + sinf(ang) * 0.84f, -0.07f);
    }
    glEnd();

    
    glBegin(GL_QUAD_STRIP);
    for (int s = 0; s <= 24; s++) {
        float ang = (180.0f * s / 24.0f) * 0.0174533f;
        float x = 0.88f + cosf(ang) * 0.88f;
        float y = 1.55f + sinf(ang) * 0.84f;
        glNormal3f(cosf(ang), sinf(ang), 0);
        glVertex3f(x, y,  0.07f);
        glVertex3f(x, y, -0.07f);
    }
    glEnd();

   
    glColor3f(0.96f, 0.82f, 0.25f);
    ball(1.48f, 1.05f, 0.11f, 0.11f, 0.11f, 0.10f);
    glPushMatrix();
    glTranslatef(0.88f, 1.35f, 0.10f);
    glutSolidTorus(0.05f, 0.26f, 10, 20);
    glPopMatrix();

    glPopMatrix();
}

void Houses::draw() {
    glGetDoublev(GL_MODELVIEW_MATRIX, mv);
    glGetDoublev(GL_PROJECTION_MATRIX, pr);
    glGetIntegerv(GL_VIEWPORT, vp);
    glPushAttrib(GL_LIGHTING_BIT);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
    for (int i = 0; i < N; i++) {
        glPushMatrix();
        glTranslatef(POS[i][0], 0, POS[i][1]);
        glCallList(lists + i);
        drawDoor(i);
        glPopMatrix();
    }
    glPopAttrib();
}

void Houses::update(float dt) {
    for (int i = 0; i < N; i++) {
        float target = open[i] ? 100.0f : 0.0f, step = 140 * dt;
        angle[i] = angle[i] < target ? fminf(angle[i] + step, target)
                                     : fmaxf(angle[i] - step, target);
    }
}

void Houses::click(int mx, int my) {
    double a[3], b[3];
    gluUnProject(mx, vp[3] - my, 0, mv, pr, vp, &a[0], &a[1], &a[2]);
    gluUnProject(mx, vp[3] - my, 1, mv, pr, vp, &b[0], &b[1], &b[2]);
    double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    double len = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), best = 40;
    int hit = -1;
    for (int i = 0; i < N; i++) {
        double v[3] = {POS[i][0] - a[0], .8 - a[1], POS[i][1] + DOOR_Z[i] - a[2]};
        double t = (v[0] * d[0] + v[1] * d[1] + v[2] * d[2]) / len;
        double miss = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - t * t;
        if (t > 0 && t < best && miss < 1.0) { best = t; hit = i; }
    }
    if (hit >= 0) open[hit] = !open[hit];
}

bool Houses::blocked(float x, float z) const {
    for (int i = 0; i < N; i++) {
        float dx = x - POS[i][0], dz = z - POS[i][1];
        if (fabsf(hypotf(dx, dz) - RAD[i]) > .35f) continue;
        bool doorway = dz > 0 && fabsf(dx) < .7f;
        if (!doorway || angle[i] < 80) return true;
    }
    return false;
}

void Houses::toggleNearest(float x, float z) {
    int best = -1;
    float dist = 5;
    for (int i = 0; i < N; i++) {
        float d = hypotf(x - POS[i][0], z - (POS[i][1] + DOOR_Z[i]));
        if (d < dist) { dist = d; best = i; }
    }
    if (best >= 0) open[best] = !open[best];
}