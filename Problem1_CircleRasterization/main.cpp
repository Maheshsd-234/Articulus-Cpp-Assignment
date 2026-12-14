#include "MyCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for the coding challenge (the singleton takes ownership of it)
    MyCanvas* canvas = new MyCanvas();
    canvas->create(640, 640, "Problem 1 - Circle Rasterization");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
