#include "CircleFitCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    return Canvas::run(std::make_unique<CircleFitCanvas>(), 400, 400, "Best-Fit Circle");
}
