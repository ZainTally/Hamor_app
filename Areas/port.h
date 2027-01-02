#ifndef PORT_H
#define PORT_H
#include <GL/freeglut.h>

// الميناء: كبسة بالماوس على الباب/اللمبات، وسفينتين بتنركبوا
class Port {
public:
    Port();
    void init();
    void update(float dt);
    void draw();
    void click(int mouseX, int mouseY);
    bool blocked(float x, float z) const;         // إحداثيات العالم
    float ground(float x, float z) const;
    bool ride(float dt, float forward, float turn, float target[3]);
    bool toggleRide(float& x, float& z);
    bool isRiding() const { return riding >= 0; }

private:
    struct Ship { float x, z, heading, len; };
    float time;
    int riding;
    bool doorOpen;
    float doorAngle;
    GLuint woodTex, lists;
    GLUquadric* quad;
    Ship ship[2];
    bool lampOn[3];
    double mv[16], pr[16];
    int vp[4];

    void makeWoodTexture();
    void box(float cx, float cy, float cz, float sx, float sy, float sz);
    void cylinder(float radius, float length);
    void ball(float x, float y, float z, float sx, float sy, float sz);
    void post(float x, float y, float z, float r, float h);
    void buildStatic();
    void buildBooth();
    void buildCrane();
    void beam(float x0, float y0, float x1, float y1, float z, float t);
    void buildBoat();
    void buildSubmarine();
    void drawDoor();
    bool canSail(int i, float x, float z, float heading) const;
};
#endif
