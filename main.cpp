
#include <GL/freeglut.h>
#include "Environment/seafloor.h"
#include "Core/camera.h"
// Window settings
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;

// Function declarations
void init();
void display();
void reshape(int width, int height);

int main(int argc, char **argv)
{
    // Initialize GLUT
    glutInit(&argc, argv);

    // Enable double buffering and depth testing
    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH);

    // Window size
    glutInitWindowSize(
        WINDOW_WIDTH,
        WINDOW_HEIGHT);

    // Window position
    glutInitWindowPosition(100, 100);

    // Create window
    glutCreateWindow("Hamor World");

    // Initialize OpenGL
    init();

    // Register callbacks
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);

    // Start main loop
    glutMainLoop();

    return 0;
}


void init()
{
    // Background color
    glClearColor(0.35f, 0.75f, 0.9f, 1.0f);

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    initCamera();


}

void display()
{
    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Temporary camera position
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    applyCamera();

    drawBaseSeafloor();

    glutSwapBuffers();
}

void reshape(int width, int height)
{
    if (height == 0)
        height = 1;

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(
        60.0,
        (double)width / height,
        0.1,
        200.0);

    glMatrixMode(GL_MODELVIEW);
}
