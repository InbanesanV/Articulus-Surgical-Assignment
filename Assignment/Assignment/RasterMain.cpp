#include "RasterCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    return Canvas::run(std::make_unique<RasterCanvas>(), 400, 400, "Circle Rasterization");
}
