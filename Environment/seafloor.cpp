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

// ===== الطرق: كل طريق نقاط {x, z}. عدّل النقاط لتغيّر شكله =====
struct P { float x, z; };
static const float ROAD_W = 1.5f;                 // نص عرض الطريق
static const std::vector<std::vector<P>> ROADS = {
    // الشارع الخلفي قدام البيوت، وبيكمل لليمين لورا
    {{-8,-2}, {3,-7.5f}, {15,-9}, {29,-9.5f}, {41,-9.8f}, {49,-12}, {56,-19}},
    // يمين المطعم
    {{39,-9.8f}, {41.5f,-3}, {43,4}, {41,10}},
    // الشارع الأمامي (بين المطعم والميناء)
    {{41,10}, {30,11}, {19,11.5f}, {9,13.5f}, {0,16.5f}, {-8,22}},
    // الطريق الجانبي من اليسار
    {{-10,5}, {1,8.5f}, {10,13.2f}},
};
static std::vector<std::vector<P>> roadPts;       // النقاط بعد التنعيم

static void smoothRoads() {                       // Catmull-Rom
    for (auto& r : ROADS) {
        std::vector<P> out;
        int n = (int)r.size();
        for (int i = 0; i + 1 < n; i++) {
            P a = r[i ? i - 1 : 0], b = r[i], c = r[i + 1], d = r[i + 2 < n ? i + 2 : n - 1];
            for (int k = 0; k < 24; k++) {
                float t = k / 24.0f, t2 = t * t, t3 = t2 * t;
                auto f = [&](float p0, float p1, float p2, float p3) {
                    return 0.5f * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2
                                   + (3 * p1 - p0 - 3 * p2 + p3) * t3);
                };
                out.push_back({f(a.x, b.x, c.x, d.x), f(a.z, b.z, c.z, d.z)});
            }
        }
        out.push_back(r.back());
        roadPts.push_back(out);
    }
}
static float roadDist(float x, float z) {
    float best = 1e9f;
    for (auto& r : roadPts)
        for (auto& p : r) best = fminf(best, hypotf(x - p.x, z - p.z));
    return best;
}
static void roadVertex(float x, float z, float lift) {
    glVertex3f(x, terrainHeight(x, z) + lift, z);
}
// دائرة مسطحة (لأطراف الطريق وحجارة البيوت)
static void disc(float cx, float cz, float r, float lift) {
    glBegin(GL_TRIANGLE_FAN);
    roadVertex(cx, cz, lift);
    for (int a = 0; a <= 360; a += 30)
        roadVertex(cx + r * cosf(a * .0174533f), cz + r * sinf(a * .0174533f), lift);
    glEnd();
}
static void ribbon(const std::vector<P>& r, float half, float lift) {
    for (size_t i = 0; i + 1 < r.size(); i++) {
        auto side = [&](size_t j, float& nx, float& nz) {
            P a = r[j ? j - 1 : 0], b = r[j + 1 < r.size() ? j + 1 : j];
            float dx = b.x - a.x, dz = b.z - a.z, len = hypotf(dx, dz);
            nx = -dz / len; nz = dx / len;
        };
        float ax, az, bx, bz;
        side(i, ax, az); side(i + 1, bx, bz);
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= 4; k++) {            // تقسيم بالعرض ليلحق تموجات الرمل
            float w = -half + half * k / 2;
            roadVertex(r[i].x + ax * w, r[i].z + az * w, lift);
            roadVertex(r[i + 1].x + bx * w, r[i + 1].z + bz * w, lift);
        }
        glEnd();
    }
    disc(r.front().x, r.front().z, half, lift);
    disc(r.back().x, r.back().z, half, lift);
}
static void drawRoads() {
    glNormal3f(0, 1, 0);
    glColor3f(0.52f, 0.53f, 0.55f);               // رمادي سادة على الرمل
    for (auto& r : roadPts) ribbon(r, ROAD_W, .05f);
    const float houseX[4] = {15, 24.5f, 34, 43};  // حجارة من الشارع لأبواب البيوت
    for (float x : houseX) {
        disc(x, -11.9f, .45f, .05f);
        disc(x + .15f, -11.0f, .4f, .05f);
    }
}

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

    smoothRoads();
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
    drawRoads();
    // صخور وحصى ومرجان
    srand(7);
    for (int i = 0; i < 260; i++) {
        float x = rnd(-20, 70), z = rnd(-20, 24);
        if (seaDist(x, z) > -1.5f || (x > 12 && x < 46 && z > 2)) continue;  // نترك مدخل الميناء فاضي
        if (roadDist(x, z) < ROAD_W + 1.2f) continue;      // ما في صخور عالطريق
        if (z < -11 && z > -21 && x > 10 && x < 48) continue;   // ولا جوا البيوت
        if (x > 20 && x < 38 && z > -7 && z < 9) continue;      // مكان المطعم فاضي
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
