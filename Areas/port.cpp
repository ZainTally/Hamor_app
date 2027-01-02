#include "port.h"
#include "../Environment/seafloor.h"
#include <cmath>
#include <array>
#include <vector>

static const float OX = 30, OZ = 18;      // أصل الميناء بالعالم (محلي: -Z نحو البحر)
static const float DECK_Y = 0.6f;
// ألواح الرصيف {x0, x1, z0, z1}
static const float DECK[4][4] = {{-11,-5,-13,3}, {-5,13,-5,-1}, {9,13,-14,-5}, {1,4,-1,3}};
// دوائر صلبة {x, z, r}: صناديق، براميل، رافعة، لافتة، أعمدة إنارة
static const float SOLID[][3] = {{0,-2,.65f}, {-1.1f,-2.2f,.5f}, {-5.6f,-6,.45f}, {4.5f,-1.8f,.3f},
    {7.5f,-1.8f,.3f}, {6,-1.8f,.7f}, {-6.8f,-2,.4f}, {-3.6f,-.2f,.15f}, {-8.5f,-9,.2f}, {12.4f,-1.6f,.2f}};
static const float LAMP[3][3] = {{-8.5f,4,-9}, {12.4f,4,-1.6f}, {-10.2f,2.4f,-2.0f}}; // الثالث فانوس الكشك
static const float KX = -8.8f, KZ = -3.6f, KR = 1.4f;   // كشك التذاكر (برميل)
static const float CX = 6, CZ = -1.8f;                  // مكان الرافعة
static const float NAUT[3] = {15.5f, .2f, -10}, PUFF[3] = {16.5f, 0, -17};   // مدام منفخة: برا الزاوية الخارجية

static bool onDeck(float x, float z, float m) {
    for (auto& d : DECK)
        if (x > d[0] - m && x < d[1] + m && z > d[2] - m && z < d[3] + m) return true;
    return false;
}
// الحبال: قطع على كل طرف خشب ما وراه خشب تاني {x0, z0, x1, z1}
static std::vector<std::array<float, 4>> makeRopes() {
    std::vector<std::array<float, 4>> out;
    for (auto& d : DECK) {
        // الأطراف: يسار، يمين، جهة البحر، جهة الشط
        const float e[4][4] = {{d[0], d[2], d[0], d[3]}, {d[1], d[2], d[1], d[3]},
                               {d[0], d[2], d[1], d[2]}, {d[0], d[3], d[1], d[3]}};
        const float n[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};   // اتجاه برا
        for (int k = 0; k < 4; k++) {
            if (k == 3 && d[3] == 3) continue;                      // مدخل الميناء من الشط
            float dx = e[k][2] - e[k][0], dz = e[k][3] - e[k][1];
            int count = (int)(fabsf(dx) + fabsf(dz) + .5f);         // قطعة كل وحدة
            for (int i = 0; i < count; i++) {
                float ax = e[k][0] + dx * i / count,       az = e[k][1] + dz * i / count;
                float bx = e[k][0] + dx * (i + 1) / count, bz = e[k][1] + dz * (i + 1) / count;
                float mx = (ax + bx) / 2, mz = (az + bz) / 2;
                if (onDeck(mx + n[k][0] * .05f, mz + n[k][1] * .05f, 0)) continue;
                // الفتحتين: قدام الغواصة (x = -5) وقدام السفينة (x = 9)
                if ((mx == -5 || mx == 9) && mz > -10.5f && mz < -7.5f) continue;
                out.push_back({ax, az, bx, bz});
            }
        }
    }
    return out;
}
static const std::vector<std::array<float, 4>> ROPES = makeRopes();

// عمود على طرف رصيف، بس مو بمدخل رصيف تاني
static bool hasPost(int n, float x, float z) {
    const float* d = DECK[n];
    if (!(x == d[0] || x == d[1] || z == d[2])) return false;
    for (int i = 0; i < 4; i++)
        if (i != n && x >= DECK[i][0] && x <= DECK[i][1] && z >= DECK[i][2] && z <= DECK[i][3]) return false;
    return true;
}
Port::Port() : time(0), riding(-1), doorOpen(false), doorAngle(0), woodTex(0), quad(nullptr),
    ship{{7, -9, 90, 3.0f}, {-3, -9, 90, 3.0f}}, lampOn{true, true, true} {}

// خامة خشب مولدة بالكود (بدون ملفات خارجية)
void Port::makeWoodTexture() {
    unsigned char img[64][64][3];
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            int v = 200 + (int)(30 * sinf(i * 0.9f + sinf(j * 0.2f) * 2));
            if (i % 16 == 0) v = 110;          // فواصل الألواح
            img[i][j][0] = img[i][j][1] = img[i][j][2] = (unsigned char)v;
        }
    glGenTextures(1, &woodTex);
    glBindTexture(GL_TEXTURE_2D, woodTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
}

// متوازي مستطيلات: مركز + أبعاد، مع normals و texture coords
void Port::box(float cx, float cy, float cz, float sx, float sy, float sz) {
    float x0 = cx - sx / 2, x1 = cx + sx / 2;
    float y0 = cy - sy / 2, y1 = cy + sy / 2;
    float z0 = cz - sz / 2, z1 = cz + sz / 2;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z1);  glTexCoord2f(sx, 0); glVertex3f(x1, y0, z1);
    glTexCoord2f(sx, sy); glVertex3f(x1, y1, z1); glTexCoord2f(0, sy); glVertex3f(x0, y1, z1);
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z0);  glTexCoord2f(sx, 0); glVertex3f(x0, y0, z0);
    glTexCoord2f(sx, sy); glVertex3f(x0, y1, z0); glTexCoord2f(0, sy); glVertex3f(x1, y1, z0);
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z1);  glTexCoord2f(sz, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(sz, sy); glVertex3f(x1, y1, z0); glTexCoord2f(0, sy); glVertex3f(x1, y1, z1);
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z0);  glTexCoord2f(sz, 0); glVertex3f(x0, y0, z1);
    glTexCoord2f(sz, sy); glVertex3f(x0, y1, z1); glTexCoord2f(0, sy); glVertex3f(x0, y1, z0);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y1, z1);  glTexCoord2f(sx, 0); glVertex3f(x1, y1, z1);
    glTexCoord2f(sx, sz); glVertex3f(x1, y1, z0); glTexCoord2f(0, sz); glVertex3f(x0, y1, z0);
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z0);  glTexCoord2f(sx, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(sx, sz); glVertex3f(x1, y0, z1); glTexCoord2f(0, sz); glVertex3f(x0, y0, z1);
    glEnd();
}

void Port::cylinder(float radius, float length) {
    gluCylinder(quad, radius, radius, length, 16, 1);
    gluQuadricOrientation(quad, GLU_INSIDE);
    gluDisk(quad, 0, radius, 16, 1);
    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glPushMatrix();
    glTranslatef(0, 0, length);
    gluDisk(quad, 0, radius, 16, 1);
    glPopMatrix();
}

// القارب: مقدمته باتجاه +X ومركزه (0,0,0)
void Port::buildBoat() {
    const float p[5][2] = {{-2,-0.8f}, {1.2f,-0.8f}, {2.3f,0}, {1.2f,0.8f}, {-2,0.8f}};
    const float k = 0.7f;                          // تضييق القاع

    glEnable(GL_TEXTURE_2D);
    glColor3f(0.50f, 0.28f, 0.12f);
    for (int i = 0; i < 5; i++) {                  // جوانب الهيكل
        const float* a = p[i];
        const float* b = p[(i + 1) % 5];
        float nx = b[1] - a[1], nz = a[0] - b[0];
        glNormal3f(nx, 0, nz);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(a[0] * k, -0.5f, a[1] * k);
        glTexCoord2f(2, 0); glVertex3f(b[0] * k, -0.5f, b[1] * k);
        glTexCoord2f(2, 1); glVertex3f(b[0], 0.3f, b[1]);
        glTexCoord2f(0, 1); glVertex3f(a[0], 0.3f, a[1]);
        glEnd();
    }
    glNormal3f(0, 1, 0);                           // سطح القارب
    glBegin(GL_POLYGON);
    for (int i = 0; i < 5; i++) { glTexCoord2f(p[i][0], p[i][1]); glVertex3f(p[i][0], 0.3f, p[i][1]); }
    glEnd();
    glNormal3f(0, -1, 0);                          // القاع
    glBegin(GL_POLYGON);
    for (int i = 0; i < 5; i++) glVertex3f(p[i][0] * k, -0.5f, p[i][1] * k);
    glEnd();

    glColor3f(0.75f, 0.55f, 0.30f);
    box(-1.2f, 0.65f, 0, 0.9f, 0.7f, 0.9f);        // كابينة
    box(0.3f, 1.8f, 0, 0.12f, 3.0f, 0.12f);        // صارية
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.95f, 0.95f, 0.9f);                 // شراع
    glNormal3f(0, 0, 1);
    glBegin(GL_TRIANGLES);
    glVertex3f(0.35f, 3.2f, 0); glVertex3f(0.35f, 1.1f, 0); glVertex3f(1.8f, 1.1f, 0);
    glEnd();
}

// الغواصة: مقدمتها باتجاه +X ومركزها (0,0,0)
void Port::buildSubmarine() {
    glColor3f(0.95f, 0.75f, 0.1f);
    glPushMatrix();                                // الجسم
    glTranslatef(-2, 0, 0);
    glRotatef(90, 0, 1, 0);
    cylinder(0.9f, 4.0f);
    glPopMatrix();
    for (int s = -1; s <= 1; s += 2) {             // المقدمة والمؤخرة
        glPushMatrix();
        glTranslatef(2.0f * s, 0, 0);
        gluSphere(quad, 0.9, 16, 16);
        glPopMatrix();
    }
    box(0.2f, 1.15f, 0, 1.2f, 0.7f, 0.7f);         // البرج
    glColor3f(0.3f, 0.3f, 0.3f);
    box(0.4f, 1.9f, 0, 0.12f, 0.8f, 0.12f);        // منظار
    box(0.55f, 2.3f, 0, 0.4f, 0.12f, 0.12f);
    box(-3.0f, 0, 0, 0.15f, 1.4f, 0.2f);           // مروحة
    box(-3.0f, 0, 0, 0.15f, 0.2f, 1.4f);
    for (int i = -1; i <= 1; i++) {                // إطارات النوافذ
        glPushMatrix();
        glTranslatef(i * 1.2f, 0.1f, 0.9f);
        glutSolidTorus(0.06, 0.3, 8, 20);
        glPopMatrix();
    }
    glColor3f(0.55f, 0.85f, 1.0f);                 // زجاج النوافذ
    for (int i = -1; i <= 1; i++) {
        glPushMatrix(); glTranslatef(i * 1.2f, 0.1f, 0.91f); gluDisk(quad, 0, 0.27, 20, 1); glPopMatrix();
    }
}

void Port::ball(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix(); glTranslatef(x, y, z); glScalef(sx, sy, sz); gluSphere(quad, 1, 20, 14); glPopMatrix();
}
void Port::post(float x, float y, float z, float r, float h) {
    glPushMatrix(); glTranslatef(x, y, z); glRotatef(-90, 1, 0, 0); cylinder(r, h); glPopMatrix();
}
// لوح واحد من البرميل: منتفخ بالنص، من ارتفاع y0 إلى y1 (فوق الرصيف)
static void stave(float a, float y0, float y1, float extra) {
    const float H = 3.0f, RAD = .0174533f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 6; i++) {
        float y = y0 + (y1 - y0) * i / 6;
        float r = KR + .22f * sinf(3.14159f * y / H) + extra;
        glNormal3f(sinf(a * RAD), 0, cosf(a * RAD));
        for (float side = -7.5f; side <= 7.5f; side += 15)
            glVertex3f(KX + r * sinf((a + side) * RAD), DECK_Y + y, KZ + r * cosf((a + side) * RAD));
    }
    glEnd();
}
void Port::buildBooth() {
    glDisable(GL_TEXTURE_2D);
    for (int a = 0; a < 360; a += 15) {
        bool window = a <= 15 || a >= 345;          // النافذة نحو الشط
        bool door = a >= 75 && a <= 105;            // الباب من جهة الممشى
        if (a % 30) glColor3f(.62f, .40f, .18f); else glColor3f(.54f, .33f, .14f);
        if (door) stave(a, 2.2f, 3, 0);
        else if (window) { stave(a, 0, 1.2f, 0); stave(a, 2.3f, 3, 0); }
        else stave(a, 0, 3, 0);

        glColor3f(.24f, .24f, .27f);                // الأطواق الحديدية
        if (!door) stave(a, .35f, .52f, .03f);
        stave(a, 2.55f, 2.72f, .03f);

        glColor3f(.45f, .27f, .12f);                // الغطا
        float r = KR + .06f, t = (a - 7.5f) * .0174533f, u = (a + 7.5f) * .0174533f;
        glNormal3f(0, 1, 0);
        glBegin(GL_TRIANGLES);
        glVertex3f(KX, DECK_Y + 3.1f, KZ);
        glVertex3f(KX + r * sinf(t), DECK_Y + 3, KZ + r * cosf(t));
        glVertex3f(KX + r * sinf(u), DECK_Y + 3, KZ + r * cosf(u));
        glEnd();
    }

    glColor3f(.45f, .27f, .12f);
    box(KX, DECK_Y + 1.18f, KZ + 1.55f, 1.3f, .14f, .6f);     // رف البيع
    box(KX, DECK_Y + .9f, KZ, .8f, .1f, .8f);                 // طاولة جوا
    box(KX, DECK_Y + .45f, KZ, .15f, .9f, .15f);
    glColor3f(.95f, .9f, .6f);
    box(KX - .2f, DECK_Y + 1.0f, KZ, .3f, .1f, .2f);          // تذاكر

    for (int i = 0; i < 6; i++) {                             // المظلة المخططة
        float x0 = KX - .9f + i * .3f, x1 = x0 + .3f;
        if (i % 2) glColor3f(.95f, .95f, .92f); else glColor3f(.15f, .45f, .75f);
        glNormal3f(0, 1, .6f);
        glBegin(GL_QUADS);
        glVertex3f(x0, DECK_Y + 2.65f, KZ + 1.5f); glVertex3f(x1, DECK_Y + 2.65f, KZ + 1.5f);
        glVertex3f(x1, DECK_Y + 2.25f, KZ + 2.3f); glVertex3f(x0, DECK_Y + 2.25f, KZ + 2.3f);
        glEnd();
        glBegin(GL_TRIANGLES);                                // الطرف المسنن
        glVertex3f(x0, DECK_Y + 2.25f, KZ + 2.3f); glVertex3f(x1, DECK_Y + 2.25f, KZ + 2.3f);
        glVertex3f(x0 + .15f, DECK_Y + 2.05f, KZ + 2.3f);
        glEnd();
    }

    glColor3f(.3f, .2f, .1f);                                 // العلم
    post(KX + .4f, DECK_Y + 3, KZ, .05f, 1.4f);
    glColor3f(.85f, .2f, .15f);
    glNormal3f(0, 0, 1);
    glBegin(GL_TRIANGLES);
    glVertex3f(KX + .45f, DECK_Y + 4.4f, KZ); glVertex3f(KX + .45f, DECK_Y + 3.9f, KZ);
    glVertex3f(KX + 1.2f, DECK_Y + 4.15f, KZ);
    glEnd();

    glColor3f(.55f, .35f, .16f);                              // برميل صغير جنب الكشك
    post(-6.8f, DECK_Y, -2, .38f, .95f);
    glColor3f(.24f, .24f, .27f);
    post(-6.8f, DECK_Y + .2f, -2, .4f, .08f); post(-6.8f, DECK_Y + .7f, -2, .4f, .08f);
    glEnable(GL_TEXTURE_2D);
}
// قضيب مائل بمستوى XY بين نقطتين
void Port::beam(float x0, float y0, float x1, float y1, float z, float t) {
    glPushMatrix();
    glTranslatef((x0 + x1) / 2, (y0 + y1) / 2, z);
    glRotatef(atan2f(y1 - y0, x1 - x0) * 57.2958f, 0, 0, 1);
    box(0, 0, 0, hypotf(x1 - x0, y1 - y0), t, t);
    glPopMatrix();
}
void Port::buildCrane() {
    const float top = DECK_Y + 4;
    glColor3f(.38f, .52f, .68f);                              // هيكل أزرق
    for (int s = -1; s <= 1; s += 2) {
        box(CX + s * 1.5f, DECK_Y + .25f, CZ, .6f, .5f, .6f);         // قاعدة
        box(CX + s * 1.5f, DECK_Y + 2, CZ, .3f, 4, .3f);              // عمود
        beam(CX + s * 1.5f, top - .8f, CX + s * .7f, top, CZ, .16f);  // دعامة
        beam(CX + s * 1.5f, top + .15f, CX, top + .7f, CZ, .14f);     // القمة
    }
    box(CX, top, CZ, 3.7f, .35f, .35f);                       // الجسر
    box(CX, top + .35f, CZ, .14f, .7f, .14f);
    ball(CX, top + .8f, CZ, .14f, .14f, .14f);

    glColor3f(.25f, .25f, .28f);                              // بكرة وحبل
    ball(CX, top - .3f, CZ, .18f, .18f, .12f);
    box(CX, top - .75f, CZ, .05f, 1.1f, .05f);
    beam(CX - .6f, 2.9f, CX, top - 1.25f, CZ, .04f);
    beam(CX, top - 1.25f, CX + .6f, 2.9f, CZ, .04f);

    glColor3f(.75f, .55f, .28f);                              // القفص الخشبي
    box(CX, 1.7f, CZ, 1.3f, .12f, 1.1f);
    box(CX, 2.9f, CZ, 1.3f, .12f, 1.1f);
    for (int i = 0; i < 5; i++)
        for (int s = -1; s <= 1; s += 2)
            box(CX - .6f + i * .3f, 2.3f, CZ + s * .5f, .07f, 1.2f, .07f);
    for (int s = -1; s <= 1; s += 2)
        beam(CX - .6f, 1.75f, CX + .6f, 2.85f, CZ + s * .55f, .08f);
}
void Port::buildStatic() {
    glEnable(GL_TEXTURE_2D);
    for (int n = 0; n < 4; n++) {                  // ألواح منفصلة + أعمدة وحبال
        const float* d = DECK[n];
        int i = 0;
        for (float z = d[2]; z < d[3]; z += 0.5f, i++) {
            float t = 0.04f * (i * 7 % 5);
            glColor3f(0.58f + t, 0.37f + t * .7f, 0.19f);
            for (float x = d[0]; x < d[1]; x += 1)  // تقسيم حتى يبين ضو اللمبة
                box(x + .5f, DECK_Y - .1f, z + .25f, 1, .2f, .45f);
        }
        glColor3f(0.36f, 0.23f, 0.12f);
        for (float x = d[0]; x <= d[1]; x += 4)
            for (float z = d[2]; z <= d[3]; z += 4) {
                if (hasPost(n, x, z)) post(x, -3, z, .22f, 4.4f);
            }
    }
    for (auto& r : ROPES) {                        // عمودين صغار وحبلين
        glColor3f(0.36f, 0.23f, 0.12f);
        post(r[0], DECK_Y, r[1], .08f, .95f);
        post(r[2], DECK_Y, r[3], .08f, .95f);
        glColor3f(0.85f, 0.72f, 0.45f);
        float mx = (r[0] + r[2]) / 2, mz = (r[1] + r[3]) / 2;
        float sx = fmaxf(fabsf(r[2] - r[0]), .07f), sz = fmaxf(fabsf(r[3] - r[1]), .07f);
        box(mx, DECK_Y + .45f, mz, sx, .07f, sz);
        box(mx, DECK_Y + .85f, mz, sx, .07f, sz);
    }
    buildBooth();
    box(0, 1.05f, -2, .9f, .9f, .9f);  box(-1.1f, .95f, -2.2f, .7f, .7f, .7f);   // صناديق
    post(-5.6f, DECK_Y, -6, .45f, 1);                                           // برميل
    box(-3.6f, -.4f, -.2f, .16f, 5.2f, .16f); box(-3.6f, 2.2f, -.2f, 1.5f, .7f, .1f); // لافتة
    glDisable(GL_TEXTURE_2D);

    for (int i = 0; i < 12; i++) {                 // مظلة مخططة أزرق وأبيض
        float a = i * .5236f, b = a + .5236f;
        if (i % 2) glColor3f(.95f, .95f, .92f); else glColor3f(.15f, .45f, .75f);
        glNormal3f(sinf(a + .26f), 1, cosf(a + .26f));
        glBegin(GL_TRIANGLES);
        glVertex3f(KX, 4.3f, KZ);
        glVertex3f(KX + 2.4f * sinf(a), 3.0f, KZ + 2.4f * cosf(a));
        glVertex3f(KX + 2.4f * sinf(b), 3.0f, KZ + 2.4f * cosf(b));
        glEnd();
    }
    buildCrane();

    glColor3f(.2f, .22f, .25f);                    // أعمدة الإنارة
    for (int i = 0; i < 2; i++) post(LAMP[i][0], DECK_Y, LAMP[i][2], .09f, 3.2f);

    for (int i = 0; i < 9; i++) {                  // صدفة النوتيلوس (لولب مخطط)
        float a = i * .65f, r = 1.6f * powf(.84f, i);
        if (i % 2) glColor3f(.75f, .35f, .18f); else glColor3f(.96f, .9f, .8f);
        ball(NAUT[0] + cosf(a) * (1.6f - r) , NAUT[1] + .3f + sinf(a) * (1.6f - r), NAUT[2] + i * .04f, r, r, r * .6f);
    }
    glColor3f(.9f, .65f, .5f);
    for (int i = -2; i <= 2; i++) ball(NAUT[0] - 1.8f, NAUT[1] - .3f + i * .18f, NAUT[2] + i * .12f, .7f, .08f, .08f);
}
void Port::init() {
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    makeWoodTexture();
    lists = glGenLists(3);
    glPushAttrib(GL_ENABLE_BIT);
    glNewList(lists, GL_COMPILE);     buildStatic();    glEndList();
    glNewList(lists + 1, GL_COMPILE); buildBoat();      glEndList();
    glNewList(lists + 2, GL_COMPILE); buildSubmarine(); glEndList();
    glPopAttrib();
}
void Port::draw() {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushMatrix();
    glTranslatef(OX, 0, OZ);
    glRotatef(180, 0, 1, 0);
    glGetDoublev(GL_MODELVIEW_MATRIX, mv);          // للنقر بالماوس
    glGetDoublev(GL_PROJECTION_MATRIX, pr);
    glGetIntegerv(GL_VIEWPORT, vp);

    for (int i = 0; i < 3; i++) {
        GLenum L = GL_LIGHT1 + i;
        if (!lampOn[i]) { glDisable(L); continue; }
        GLfloat pos[] = {LAMP[i][0], LAMP[i][1], LAMP[i][2], 1}, col[] = {1.6f, 1.15f, .55f, 1};
        glEnable(L);
        glLightfv(L, GL_POSITION, pos);
        glLightfv(L, GL_DIFFUSE, col);
        glLightf(L, GL_QUADRATIC_ATTENUATION, .06f);
    }
    glBindTexture(GL_TEXTURE_2D, woodTex);
    glCallList(lists);
    glDisable(GL_TEXTURE_2D);
    drawDoor();

    for (int i = 0; i < 2; i++) {
        glPushMatrix();
        glTranslatef(ship[i].x, (i ? -.3f : 0) + sinf(time * 1.5f + i) * .07f, ship[i].z);
        glRotatef(ship[i].heading, 0, 1, 0);
        glBindTexture(GL_TEXTURE_2D, woodTex);
        glCallList(lists + 1 + i);
        glDisable(GL_TEXTURE_2D);
        glPopMatrix();
    }
    float by = PUFF[1] + sinf(time) * .1f;          // السمكة المنفوخة
    glColor3f(.95f, .72f, .35f); ball(PUFF[0], by, PUFF[2], 1.2f, 1.05f, 1.05f);
    glColor3f(.75f, .45f, .18f); ball(PUFF[0] + 1.4f, by, PUFF[2], .35f, .55f, .08f);
    for (int i = 0; i < 40; i++) {
        float a = i * 2.4f, h = 1 - i / 20.0f, r = sqrtf(1 - h * h);
        ball(PUFF[0] + 1.2f * r * cosf(a), by + h * 1.05f, PUFF[2] + r * sinf(a), .07f, .07f, .07f);
    }
    for (int e = -1; e <= 1; e += 2) {              // العينين
        glColor3f(1, 1, 1); ball(PUFF[0] - .8f, by + .35f, PUFF[2] + e * .7f, .25f, .25f, .25f);
        glColor3f(0, 0, 0); ball(PUFF[0] - .9f, by + .37f, PUFF[2] + e * .92f, .1f, .1f, .1f);
    }

    for (int i = 0; i < 4; i++) {                   // عوامات
        float x = -12 + i * 9.0f, y = SEA_Y + sinf(time * 2 + i) * .1f;
        if (i % 2) glColor3f(.95f, .75f, .15f); else glColor3f(.85f, .2f, .15f);
        ball(x, y, -20, .45f, .55f, .45f); post(x, y, -20, .04f, 1.4f);
    }
    for (int i = 0; i < 3; i++) {                   // اللمبات + توهج
        const float* p = LAMP[i];
        glDisable(GL_LIGHTING);
        if (lampOn[i]) glColor3f(1, .95f, .6f); else glColor3f(.3f, .3f, .28f);
        ball(p[0], p[1], p[2], .28f, .28f, .28f);
        if (lampOn[i]) {
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
            glColor4f(1, .8f, .3f, .18f);
            ball(p[0], p[1], p[2], .55f, .55f, .55f); ball(p[0], p[1], p[2], .9f, .9f, .9f);
            glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        }
        glEnable(GL_LIGHTING);
    }
    glPopMatrix();
    glPopAttrib();
}
void Port::drawDoor() {                             // باب مسطح، مفصله من جهة النافذة
    glPushMatrix();
    glTranslatef(KX + 1.45f, DECK_Y, KZ + .6f);
    glRotatef(-doorAngle, 0, 1, 0);
    glColor3f(.35f, .2f, .1f);  box(0, 1.1f, -.6f, .1f, 2.2f, 1.2f);
    glColor3f(.95f, .8f, .2f);  box(.09f, 1.1f, -1.0f, .08f, .12f, .12f);
    glPopMatrix();
}
void Port::update(float dt) {
    time += dt;
    float target = doorOpen ? 100.0f : 0.0f, step = 150 * dt;
    doorAngle = doorAngle < target ? fminf(doorAngle + step, target) : fmaxf(doorAngle - step, target);
}
bool Port::blocked(float wx, float wz) const {
    float x = OX - wx, z = OZ - wz, r = .3f;
    bool deck = onDeck(x, z, .02f);   // الأرصفة المتلاصقة ما بينها فراغ
    if (!deck && (terrainHeight(wx, wz) < -.6f || sceneryHit(wx, wz, r))) return true; // ما منمشي عالمي
    for (auto& q : ROPES) {           // ما فينا نقطع الحبل
        float cx = fmaxf(q[0], fminf(x, q[2])), cz = fmaxf(q[1], fminf(z, q[3]));
        if (hypotf(x - cx, z - cz) < r + .05f) return true;
    }
    for (auto& s : SOLID)
        if (hypotf(x - s[0], z - s[1]) < r + s[2]) return true;
    for (int n = 0; n < 4; n++) {                   // أعمدة الرصيف
        const float* d = DECK[n];
        for (float px = d[0]; px <= d[1]; px += 4)
            for (float pz = d[2]; pz <= d[3]; pz += 4)
                if (hasPost(n, px, pz) && hypotf(x - px, z - pz) < r + .18f) return true;
    }
    for (int a = 0; a < 360; a += 15)               // حيط البرميل
        if ((a < 75 || a > 105) && hypotf(x - KX - KR * sinf(a * .0174533f), z - KZ - KR * cosf(a * .0174533f)) < r + .1f) return true;
    return doorAngle < 80 && fabsf(x - (KX + 1.45f)) < r && fabsf(z - KZ) < .65f;
}
float Port::ground(float wx, float wz) const {
    float h = terrainHeight(wx, wz);
    float x = OX - wx, z = OZ - wz;
    return onDeck(x, z, 0) ? fmaxf(DECK_Y, h) : h;
}
// هل السفينة i بتقدر تكون هون؟ منفحص المقدمة والوسط والمؤخرة
bool Port::canSail(int i, float x, float z, float heading) const {
    float c = cosf(heading * .0174533f), s = -sinf(heading * .0174533f);
    for (float k = -2.4f; k <= 2.4f; k += 1.2f) {
        float px = x + c * k, pz = z + s * k;
        if (onDeck(px, pz, .9f) || terrainHeight(OX - px, OZ - pz) > -1.0f || fabsf(px) > 45 || pz < -60) return false;
        if (hypotf(px - NAUT[0], pz - NAUT[2]) < 2.6f || hypotf(px - PUFF[0], pz - PUFF[2]) < 2.1f) return false;
        for (int b = 0; b < 4; b++)
            if (hypotf(px - (-12 + b * 9.0f), pz + 20) < 1.3f) return false;
        const Ship& o = ship[1 - i];
        float oc = cosf(o.heading * .0174533f), os = -sinf(o.heading * .0174533f);
        for (float m = -2; m <= 2; m += 1)
            if (hypotf(px - o.x - oc * m, pz - o.z - os * m) < 1.7f) return false;
    }
    return true;
}
bool Port::ride(float dt, float forward, float turn, float t[3]) {
    if (riding < 0) return false;
    Ship& s = ship[riding];
    float h = s.heading - turn * 60 * dt;
    if (canSail(riding, s.x, s.z, h)) s.heading = h;
    float nx = s.x + cosf(s.heading * .0174533f) * forward * 5 * dt;
    float nz = s.z - sinf(s.heading * .0174533f) * forward * 5 * dt;
    if (canSail(riding, nx, nz, s.heading)) { s.x = nx; s.z = nz; }
    t[0] = OX - s.x; t[1] = 1; t[2] = OZ - s.z;
    return true;
}
// F: ركوب/نزول. عند النزول ترجع true ومعها مكان على الرصيف أو الشط
bool Port::toggleRide(float& wx, float& wz) {
    float x = OX - wx, z = OZ - wz;
    if (riding < 0) {
        for (int i = 0; i < 2; i++)
            if (hypotf(x - ship[i].x, z - ship[i].z) < 6) { riding = i; break; }
        return false;
    }
    const Ship& s = ship[riding];
    for (float r = 1; r <= 5; r += .5f)
        for (int a = 0; a < 360; a += 15) {
            float px = OX - s.x - r * cosf(a * .0174533f), pz = OZ - s.z - r * sinf(a * .0174533f);
            if (!blocked(px, pz)) { wx = px; wz = pz; riding = -1; return true; }
        }
    return false;
}
// شعاع من الماوس ضد كرة حول كل عنصر قابل للنقر
void Port::click(int mx, int my) {
    double a[3], b[3];
    gluUnProject(mx, vp[3] - my, 0, mv, pr, vp, &a[0], &a[1], &a[2]);
    gluUnProject(mx, vp[3] - my, 1, mv, pr, vp, &b[0], &b[1], &b[2]);
    double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    double len = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), best = 40;
    int hit = -1;
    auto test = [&](int id, float x, float y, float z, float r) {
        double v[3] = {x - a[0], y - a[1], z - a[2]};
        double t = (v[0] * d[0] + v[1] * d[1] + v[2] * d[2]) / len;
        double miss = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - t * t;
        if (t > 0 && t < best && miss < r * r) { best = t; hit = id; }
    };
    for (int i = 0; i < 3; i++) test(i, LAMP[i][0], LAMP[i][1], LAMP[i][2], .6f);
    float an = doorAngle * .0174533f;               // مكان الباب حتى وهو مفتوح
    test(3, KX + 1.45f + .6f * sinf(an), DECK_Y + 1.1f, KZ + .6f - .6f * cosf(an), .9f);
    if (hit >= 0 && hit < 3) lampOn[hit] = !lampOn[hit];
    if (hit == 3) doorOpen = !doorOpen;
}
