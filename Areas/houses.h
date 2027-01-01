#pragma once
#include <GL/freeglut.h>


class Houses {
public:
    void init();
    void update(float dt);                
    void draw();
    void click(int mouseX, int mouseY);     
    bool blocked(float x, float z) const;
    void toggleNearest(float x, float z);   

private:
    static const int N = 4;
    bool  open[N] = {};
    float angle[N] = {};
    GLuint lists = 0;
    double mv[16], pr[16];
    int vp[4];
    void buildPineapple();
    void buildRock();
    void buildSpiralShell();
    void buildTeapot();
    void drawDoor(int i);
};