#include "RasterCanvas.h"
#include "../Shared/GridDrawing.h"

#include <cmath>
#include <cstdlib>
#include <utility>

void RasterCanvas::display()
{
    clear();
    const GridLayout layout(_width, _height);
    const auto* completed = std::get_if<Completed>(&state_);
    const GridMask empty;
    drawGrid(layout, completed ? completed->result.highlighted : empty, [this](Point2D pixel, bool selected, double diameter) {
        const Rgb color = pointColor(selected);
        drawPointPx(pixel.x, pixel.y, diameter, color.r, color.g, color.b);
    });
    if (layout.valid()) {
        if (completed) {
            const auto& bounds = completed->result.bounds;
            drawOverlay(layout, completed->circle, bounds ? &*bounds : nullptr);
        } else if (const auto* draft = std::get_if<Draft>(&state_)) {
            drawOverlay(layout, draft->circle, nullptr);
        }
    }
    swapBuffers();
}

void RasterCanvas::drawOverlay(const GridLayout& layout, const Circle& circle, const RadialBounds* bounds)
{
    const Point2D center = layout.toPixel(circle.center);
    drawCirclePx(center.x, center.y, layout.lengthToPixel(circle.radius), 3.0,
                 SelectedBlue.r, SelectedBlue.g, SelectedBlue.b);
    if (bounds) {
        drawCirclePx(center.x, center.y, layout.lengthToPixel(bounds->inner), 1.0,
                     BoundRed.r, BoundRed.g, BoundRed.b);
        if (bounds->outer != bounds->inner) {
            drawCirclePx(center.x, center.y, layout.lengthToPixel(bounds->outer), 1.0,
                         BoundRed.r, BoundRed.g, BoundRed.b);
        }
    }
}

void RasterCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    const Point2D pixel{static_cast<double>(x), static_cast<double>(y)};
    if (state == GLUT_DOWN && x >= 0 && x < _width && y >= 0 && y < _height) {
        const auto center = GridLayout(_width, _height).toGrid(pixel);
        if (center) {
            state_ = Draft{{*center, 0.0}, _width, _height};
            refresh();
        }
    } else if (state == GLUT_UP) {
        auto* draft = std::get_if<Draft>(&state_);
        if (!draft) {
            return;
        }
        if (updateDraft(*draft, pixel)) {
            if (auto result = rasterizeCircle(draft->circle)) {
                state_ = Completed{draft->circle, std::move(*result)};
                refresh();
                return;
            }
        }
        state_ = std::monostate{};
        refresh();
    }
}

void RasterCanvas::onMouseMotion(int x, int y)
{
    if (auto* draft = std::get_if<Draft>(&state_)) {
        if (updateDraft(*draft, {static_cast<double>(x), static_cast<double>(y)})) {
            refresh();
        }
    }
}

bool RasterCanvas::updateDraft(Draft& draft, Point2D pixel)
{
    const auto position = GridLayout(_width, _height).toGrid(pixel);
    if (!position) {
        return false;
    }
    const double radius = std::hypot(position->x - draft.circle.center.x, position->y - draft.circle.center.y);
    if (!std::isfinite(radius)) {
        return false;
    }
    draft.circle.radius = radius;
    return true;
}

void RasterCanvas::onResize(int width, int height)
{
    if (const auto* draft = std::get_if<Draft>(&state_)) {
        if (width != draft->width || height != draft->height) {
            state_ = std::monostate{};
        }
    }
}

void RasterCanvas::onKeyboard(unsigned char key, int, int)
{
    if (key == 27) {
        std::exit(EXIT_SUCCESS);
    }
}
