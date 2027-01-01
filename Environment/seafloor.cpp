
#include <GL/freeglut.h>
#include "seafloor.h"

// =====================================
// World Configuration
// =====================================

// Half of the total world size
const float WORLD_HALF_SIZE = 240.0f;

// Size of each area
const float AREA_SIZE = WORLD_HALF_SIZE;

// Ground height
const float GROUND_Y = 0.0f;

// Sand color
const float SAND_R = 0.82f;
const float SAND_G = 0.72f;
const float SAND_B = 0.48f;


// =====================================
// Draw One Sand Square
// =====================================

void drawSandSquare(float minX, float minZ)
{
    glBegin(GL_QUADS);

        glVertex3f(minX, GROUND_Y, minZ);

        glVertex3f(
            minX + AREA_SIZE,
            GROUND_Y,
            minZ
        );

        glVertex3f(
            minX + AREA_SIZE,
            GROUND_Y,
            minZ + AREA_SIZE
        );

        glVertex3f(
            minX,
            GROUND_Y,
            minZ + AREA_SIZE
        );

    glEnd();
}


// =====================================
// Draw Base Seafloor
// =====================================

void drawBaseSeafloor()
{
    glPushMatrix();

    glColor3f(SAND_R, SAND_G, SAND_B);

    // Area 1: Houses
    drawSandSquare(
        -WORLD_HALF_SIZE,
        -WORLD_HALF_SIZE
    );

    // Area 2: Restaurant
    drawSandSquare(
        0.0f,
        -WORLD_HALF_SIZE
    );

    // Area 3: Amusement Park
    drawSandSquare(
        -WORLD_HALF_SIZE,
        0.0f
    );

    // Area 4: Harbor
    // Intentionally left without sand.

    glPopMatrix();
}
