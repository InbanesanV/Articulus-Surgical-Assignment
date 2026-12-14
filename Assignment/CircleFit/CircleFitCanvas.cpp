#include "CircleFitCanvas.h"
#include "../Shared/CircleFit.h"
#include "../Shared/GridDrawing.h"

#include <cstdlib>
#include <iostream>

namespace
{
    const char* fitErrorText(FitError error)
    {
        switch (error) {
        case FitError::InsufficientDistinctPoints:
            return "Select at least three distinct points.";
        case FitError::NonFiniteInput:
            return "The selection contains a nonfinite position.";
        case FitError::DegenerateGeometry:
            return "The selection does not resolve a circle.";
        case FitError::NumericalRange:
            return "The circle could not be represented accurately.";
        case FitError::NoConvergence:
            return "The circle fit did not converge.";
        case FitError::BestFitIsLine:
            return "The best fit is a straight line, not a finite circle.";
        }
        return "Unknown fitting error.";
    }
}

void CircleFitCanvas::display()
{
    clear();
    const GridLayout layout(_width, _height);
    if (layout.valid() && fit_) {
        const Point2D center = layout.toPixel(fit_->center);
        drawCirclePx(center.x, center.y, layout.lengthToPixel(fit_->radius), 2.0,
                     BoundRed.r, BoundRed.g, BoundRed.b);
    }
    drawGrid(layout, selected_, [this](Point2D pixel, bool selected, double diameter) {
        const Rgb color = pointColor(selected);
        drawPointPx(pixel.x, pixel.y, diameter, color.r, color.g, color.b);
    });
    swapBuffers();
}

void CircleFitCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const auto hit = GridLayout(_width, _height).hitTest({static_cast<double>(x), static_cast<double>(y)});
    if (hit) {
        toggleSelection(selected_, *hit);
        fit_.reset();
        refresh();
    }
}

void CircleFitCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (key) {
    case 27:
        std::exit(EXIT_SUCCESS);
    case 'g':
    case 'G': {
        const auto selected = selectedPoints(selected_);
        std::vector<Point2D> positions;
        positions.reserve(selected.size());
        for (const auto& point : selected) {
            positions.push_back(point.position);
        }
        const auto outcome = fitCircle(positions);
        if (const auto* result = std::get_if<FittingResult>(&outcome)) {
            fit_ = result->circle;
        } else {
            fit_.reset();
            std::cerr << "Circle fit unavailable. " << fitErrorText(std::get<FitError>(outcome)) << '\n';
        }
        refresh();
        break;
    }
    case 'c':
    case 'C':
        selected_.reset();
        fit_.reset();
        refresh();
        break;
    }
}
