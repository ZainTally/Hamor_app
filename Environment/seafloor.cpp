#include <GL/freeglut.h>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "seafloor.h"

static GLuint sandTex, list;
struct Rock { float x, z, r; };
static std::vector<Rock> rocks;

// المسافة داخل البحر (موجبة = بحر) بربع الميناء X+ Z+
static float seaDist(float x, float z) {
    return fminf(z - (18 + 1.3f * sinf(x * 0.17f)), x - (3 + 1.3f * sinf(z * 0.21f)));
}
float terrainHeight(float x, float z) {
    float d = seaDist(x, z);
    float dune = (sinf(x * 0.23f) * cosf(z * 0.19f) + 0.4f * sinf(x * 0.71f + z * 0.53f)) * 0.22f;
    float fade = fmaxf(0, fminf(1, (-d - 3) / 6));
    return dune * fade - fmaxf(0, fminf(3, (d + 2) * 0.4f));
}
static float rnd(float a, float b) { return a + (b - a) * (rand() % 1000) / 1000.0f; }

static void vertex(float x, float z) {
    float y = terrainHeight(x, z);
    glNormal3f(terrainHeight(x - .5f, z) - terrainHeight(x + .5f, z), 1,
               terrainHeight(x, z - .5f) - terrainHeight(x, z + .5f));
    float wet = y < -0.3f ? 0.68f : 1.0f;              // رمل مبلول قرب المي
    float v = 1 + 0.07f * sinf(x * 0.31f + 2 * sinf(z * 0.13f));
    glColor3f(0.93f * wet * v, 0.81f * wet * v, 0.57f * wet * v);
    glTexCoord2f(x * 0.22f, z * 0.22f);
    glVertex3f(x, y, z);
}
void initSeafloor() {
    static unsigned char img[128][128];
    for (int i = 0; i < 128; i++)
        for (int j = 0; j < 128; j++) {                // حبيبات + تموجات رمل
            int v = 222 + rand() % 34 + (int)(12 * sinf((i + 5 * sinf(j * 0.098f)) * 0.392f));
            if (rand() % 60 == 0) v -= 60;
            img[i][j] = v > 255 ? 255 : v;
        }
    glGenTextures(1, &sandTex);
    glBindTexture(GL_TEXTURE_2D, sandTex);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_LUMINANCE, 128, 128, GL_LUMINANCE, GL_UNSIGNED_BYTE, img);

    list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sandTex);
    for (int z = -80; z < 100; z++) {
        glBegin(GL_QUAD_STRIP);
        for (int x = -80; x <= 100; x++) { vertex(x, z + 1); vertex(x, z); }
        glEnd();
    }
    // باقي العالم: {x0, z0, x1, z1}
    const float far_[4][4] = {{-240,-240,240,-80}, {-240,-80,-80,240}, {100,-80,240,240}, {-80,100,100,240}};
    for (auto& q : far_) {
        bool sea = seaDist((q[0] + q[2]) / 2, (q[1] + q[3]) / 2) > 0;
        float y = sea ? -3 : 0;
        glColor3f(0.9f, 0.78f, 0.55f); glNormal3f(0, 1, 0);
        glBegin(GL_QUADS);
        glVertex3f(q[0], y, q[3]); glVertex3f(q[2], y, q[3]); glVertex3f(q[2], y, q[1]); glVertex3f(q[0], y, q[1]);
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
    // صخور وحصى ومرجان
    srand(7);
    for (int i = 0; i < 260; i++) {
        float x = rnd(-20, 70), z = rnd(-20, 24);
        if (seaDist(x, z) > -1.5f || (x > 12 && x < 46 && z > 2)) continue;  // نترك مدخل الميناء فاضي
        float y = terrainHeight(x, z);
        glPushMatrix();
        glTranslatef(x, y, z);
        if (i % 12 == 0) {                              // مرجان
            glColor3f(0.9f, 0.35f + rnd(0, .2f), 0.5f);
            for (int b = 0; b < 5; b++) {
                glPushMatrix();
                glRotatef(b * 72, 0, 1, 0); glRotatef(-90 + (b ? 30 : 0), 1, 0, 0);
                glutSolidCone(0.14, rnd(0.8f, 1.4f), 8, 3);
                glPopMatrix();
            }
            rocks.push_back({x, z, 0.5f});
        } else {
            float r = i % 5 ? rnd(0.05f, 0.16f) : rnd(0.4f, 0.9f);
            glColor3f(0.5f, 0.47f, 0.43f);
            glScalef(r, r * 0.6f, r * 0.8f);
            glutSolidSphere(1, 9, 7);
            if (r > 0.3f) rocks.push_back({x, z, r});
        }
        glPopMatrix();
    }
    glEndList();
}
void drawBaseSeafloor() { glCallList(list); }

bool sceneryHit(float x, float z, float r) {
    for (auto& k : rocks)
        if (hypotf(x - k.x, z - k.z) < r + k.r) return true;
    return false;
}
static void wave(float x, float z, float t) {
    float a = x * 0.6f + t * 1.4f, b = z * 0.45f + x * 0.25f + t, c = (x - z) * 1.3f + t * 2.2f;
    float y = SEA_Y + 0.07f * sinf(a) + 0.08f * sinf(b) + 0.025f * sinf(c);
    glNormal3f(-(0.042f * cosf(a) + 0.02f * cosf(b) + 0.033f * cosf(c)) * 2, 1,
               -(0.036f * cosf(b) - 0.033f * cosf(c)) * 2);
    float d = seaDist(x, z);
    float deep = fmaxf(0, fminf(1, d / 12));
    float foam = fmaxf(0, 1 - fabsf(d + 0.4f - 0.35f * sinf(t + x * 0.5f + z * 0.4f)) * 1.6f);
    glColor4f(0.20f - 0.17f * deep + foam, 0.70f - 0.40f * deep + foam,
              0.74f - 0.22f * deep + foam, 0.55f + 0.3f * deep + foam * 0.3f);
    glVertex3f(x, y, z);
}
void drawSea(float t) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    GLfloat spec[] = {0.9f, 0.95f, 1, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 70);
    for (int z = 14; z < 100; z++) {
        glBegin(GL_QUAD_STRIP);
        for (int x = 0; x <= 100; x++) { wave(x, z + 1, t); wave(x, z, t); }
        glEnd();
    }
    const float far_[2][4] = {{100,14,240,240}, {0,100,100,240}};
    glColor4f(0.03f, 0.30f, 0.52f, 0.9f); glNormal3f(0, 1, 0);
    for (auto& q : far_) {
        glBegin(GL_QUADS);
        glVertex3f(q[0], SEA_Y, q[3]); glVertex3f(q[2], SEA_Y, q[3]); glVertex3f(q[2], SEA_Y, q[1]); glVertex3f(q[0], SEA_Y, q[1]);
        glEnd();
    }
    glDepthMask(GL_TRUE);
    glPopAttrib();
}
