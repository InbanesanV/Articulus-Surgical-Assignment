#pragma once

#include "Canvas.h"
#include "../Shared/CircleRasterizer.h"

#include <variant>

class RasterCanvas final : public Canvas
{
public:
    void display() override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

protected:
    void onResize(int width, int height) override;

private:
    struct Draft
    {
        Circle circle;
        int width;
        int height;
    };

    struct Completed
    {
        Circle circle;
        RasterizationResult result;
    };

    bool updateDraft(Draft& draft, Point2D pixel);
    void drawOverlay(const GridLayout& layout, const Circle& circle, const RadialBounds* bounds);

    std::variant<std::monostate, Draft, Completed> state_;
};
