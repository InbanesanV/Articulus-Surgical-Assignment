// Headless tests for the GLUT-facing canvases. Canvas drawing and event-loop members are replaced by the
// recording stub below, so no window, OpenGL context or glut32.dll is needed.
#include <algorithm>
#include <bitset>
#include <cmath>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "../Assignment/Canvas.h"
#include "../Assignment/RasterCanvas.h"
#include "../CircleFit/CircleFitCanvas.h"
#include "../Shared/CircleFit.h"

// Canvas befriends this type so tests can deliver the resize that GLUT's reshape callback would.
struct CanvasTestAccess
{
    static void resize(Canvas& canvas, int width, int height) { canvas.reshape(width, height); }
};

namespace
{
    struct Dot { double x, y, diameter; int r, g, b; };
    struct Ring { double x, y, radius, width; int r, g, b; };
    struct Frame
    {
        std::vector<Dot> dots;
        std::vector<Ring> rings;
    } frame;

    int blueDots() { return static_cast<int>(std::count_if(frame.dots.begin(), frame.dots.end(), [](const Dot& d) { return d.b == 255 && d.r == 0; })); }
    int grayDots() { return static_cast<int>(std::count_if(frame.dots.begin(), frame.dots.end(), [](const Dot& d) { return d.r == 127; })); }
}

// Recording stand-ins for the members normally implemented over OpenGL in Canvas.cpp.
Canvas::Canvas() : _width(0), _height(0) {}
Canvas::~Canvas() {}
void Canvas::clear() { frame = {}; }
void Canvas::swapBuffers() {}
void Canvas::refresh() {}
void Canvas::reshape(int width, int height)
{
    _width = std::max(0, width);
    _height = std::max(0, height);
    onResize(_width, _height);
}
void Canvas::drawPointPx(double x, double y, double diameter, GLubyte r, GLubyte g, GLubyte b)
{
    frame.dots.push_back({x, y, diameter, r, g, b});
}
void Canvas::drawCirclePx(double x, double y, double radius, double width, GLubyte r, GLubyte g, GLubyte b)
{
    frame.rings.push_back({x, y, radius, width, r, g, b});
}

namespace
{
    int total = 0;
    int failed = 0;

    void expect(bool passed, const std::string& description)
    {
        ++total;
        if (!passed) {
            ++failed;
            std::cerr << "FAIL: " << description << '\n';
        }
    }

    bool near(double a, double b, double tolerance = 1e-9)
    {
        return std::abs(a - b) <= tolerance * std::max(1.0, std::abs(b));
    }

    constexpr int Size = 400;

    struct Pixel { int x, y; };

    Pixel pixelOf(double column, double row, int width = Size, int height = Size)
    {
        const Point2D p = GridLayout(width, height).toPixel({column, row});
        return {static_cast<int>(std::lround(p.x)), static_cast<int>(std::lround(p.y))};
    }

    template<class C>
    void show(C& canvas)
    {
        canvas.display();
    }

    template<class C>
    void leftDown(C& c, Pixel p) { c.onMouseButton(GLUT_LEFT_BUTTON, GLUT_DOWN, p.x, p.y); }
    template<class C>
    void leftUp(C& c, Pixel p) { c.onMouseButton(GLUT_LEFT_BUTTON, GLUT_UP, p.x, p.y); }

    std::unique_ptr<RasterCanvas> newRaster()
    {
        auto canvas = std::make_unique<RasterCanvas>();
        CanvasTestAccess::resize(*canvas, Size, Size);
        return canvas;
    }

    // Problem 1 -------------------------------------------------------------------------------------------

    void testRasterInitialAndDraft()
    {
        auto c = newRaster();
        show(*c);
        expect(frame.dots.size() == 400 && grayDots() == 400 && frame.rings.empty(), "raster: initial grid is 400 gray points, no circle");

        const Pixel center = pixelOf(10, 10), edge = pixelOf(14, 10);
        leftDown(*c, center);
        c->onMouseMotion(edge.x, edge.y);
        show(*c);
        expect(grayDots() == 400, "raster: held drag highlights nothing yet");
        expect(frame.rings.size() == 1 && frame.rings[0].width == 3.0 && frame.rings[0].b == 255,
               "raster: held drag shows one thick blue preview circle");
        expect(near(frame.rings[0].x, center.x) && near(frame.rings[0].y, center.y) &&
               near(frame.rings[0].radius, std::hypot(edge.x - center.x, edge.y - center.y), 1e-9),
               "raster: preview is centred on the press and its radius follows the pointer in pixels");
    }

    void testRasterRelease()
    {
        auto c = newRaster();
        const Pixel center = pixelOf(10, 10), edge = pixelOf(14, 10);
        leftDown(*c, center);
        c->onMouseMotion(edge.x, edge.y);
        leftUp(*c, edge);
        show(*c);

        const GridLayout layout(Size, Size);
        const Point2D gridCenter = *layout.toGrid({double(center.x), double(center.y)});
        const Point2D gridEdge = *layout.toGrid({double(edge.x), double(edge.y)});
        const auto expected = rasterizeCircle({gridCenter, std::hypot(gridEdge.x - gridCenter.x, gridEdge.y - gridCenter.y)});
        expect(expected.has_value() && expected->highlighted.count() > 0, "raster: reference rasterization is non-empty");
        expect(blueDots() == int(expected->highlighted.count()) && grayDots() == 400 - blueDots(),
               "raster: release highlights exactly the rasterized points in blue");
        const bool same = expected->bounds && expected->bounds->inner == expected->bounds->outer;
        expect(frame.rings.size() == (same ? 2u : 3u) && frame.rings[0].width == 3.0 && frame.rings[0].b == 255,
               "raster: release draws one thick blue circle plus the thin red bounds");
        expect(std::count_if(frame.rings.begin(), frame.rings.end(), [](const Ring& r) { return r.width == 1.0 && r.r == 220 && r.g == 0; }) == (same ? 1 : 2),
               "raster: red bounds are thin");

        // A new drag resets the grid.
        leftDown(*c, pixelOf(5, 5));
        show(*c);
        expect(grayDots() == 400 && frame.rings.size() == 1, "raster: second press resets the highlighted points");
    }

    void testRasterResizeAndInput()
    {
        auto c = newRaster();
        const Pixel center = pixelOf(10, 10), edge = pixelOf(14, 10);
        leftDown(*c, center);
        c->onMouseMotion(edge.x, edge.y);
        CanvasTestAccess::resize(*c, 500, 300);
        show(*c);
        expect(frame.rings.empty(), "raster: resize during a drag cancels the draft");

        leftDown(*c, pixelOf(10, 10, 500, 300));
        const Pixel e = pixelOf(14, 10, 500, 300);
        c->onMouseMotion(e.x, e.y);
        leftUp(*c, e);
        show(*c);
        const int highlighted = blueDots();
        const auto rings = frame.rings.size();
        CanvasTestAccess::resize(*c, 800, 600);
        show(*c);
        expect(highlighted > 0 && blueDots() == highlighted && frame.rings.size() == rings,
               "raster: a completed result survives resize with the same highlighted points");

        auto d = newRaster();
        d->onMouseButton(GLUT_RIGHT_BUTTON, GLUT_DOWN, center.x, center.y);
        d->onMouseMotion(edge.x, edge.y);
        show(*d);
        expect(frame.rings.empty(), "raster: right button does not start a draft");

        leftDown(*d, {-5, 10});
        d->onMouseMotion(edge.x, edge.y);
        show(*d);
        expect(frame.rings.empty(), "raster: a press outside the window is ignored");

        leftUp(*d, center);
        show(*d);
        expect(frame.rings.empty() && grayDots() == 400, "raster: release without a draft changes nothing");
    }

    // Audit A-05: a draft whose left release was lost must not outlive the next press.
    void testRasterLostRelease()
    {
        auto c = newRaster();
        leftDown(*c, pixelOf(10, 10));
        c->onMouseMotion(pixelOf(14, 10).x, pixelOf(14, 10).y);
        leftDown(*c, pixelOf(4, 4));
        show(*c);
        expect(frame.rings.size() == 1 && near(frame.rings[0].radius, 0.0) && grayDots() == 400,
               "raster: a press with no prior release starts a fresh zero-radius draft");
    }

    // Problem 2 -------------------------------------------------------------------------------------------

    std::unique_ptr<CircleFitCanvas> newFit()
    {
        auto canvas = std::make_unique<CircleFitCanvas>();
        CanvasTestAccess::resize(*canvas, Size, Size);
        return canvas;
    }

    void testFitSelection()
    {
        auto c = newFit();
        show(*c);
        expect(grayDots() == 400 && blueDots() == 0 && frame.rings.empty(), "fit: initial grid is all gray");

        leftDown(*c, pixelOf(3, 3));
        show(*c);
        expect(blueDots() == 1, "fit: click selects a point");
        leftDown(*c, pixelOf(3, 3));
        show(*c);
        expect(blueDots() == 0, "fit: second click deselects");

        const Pixel between = pixelOf(3.5, 3);
        leftDown(*c, between);
        leftUp(*c, pixelOf(3, 3));
        c->onMouseButton(GLUT_RIGHT_BUTTON, GLUT_DOWN, pixelOf(3, 3).x, pixelOf(3, 3).y);
        show(*c);
        expect(blueDots() == 0, "fit: off-point click, button release and right button are ignored");
    }

    void testFitKeys()
    {
        auto c = newFit();
        for (const auto& [col, row] : {std::pair{10, 6}, {14, 10}, {10, 14}, {6, 10}}) {
            leftDown(*c, pixelOf(col, row));
        }
        c->onKeyboard('g', 0, 0);
        show(*c);
        const GridLayout layout(Size, Size);
        const Point2D center = layout.toPixel({10, 10});
        expect(frame.rings.size() == 1 && frame.rings[0].r == 220 && frame.rings[0].width == 2.0 &&
               near(frame.rings[0].x, center.x, 1e-7) && near(frame.rings[0].y, center.y, 1e-7) &&
               near(frame.rings[0].radius, layout.lengthToPixel(4.0), 1e-7),
               "fit: G draws the exact circle through four concyclic points");
        expect(blueDots() == 4, "fit: selected points stay blue after G");

        leftDown(*c, pixelOf(1, 1));
        show(*c);
        expect(frame.rings.empty() && blueDots() == 5, "fit: changing the selection invalidates the fit");

        c->onKeyboard('G', 0, 0);
        CanvasTestAccess::resize(*c, 600, 450);
        show(*c);
        expect(frame.rings.size() == 1 && blueDots() == 5, "fit: uppercase G fits, and the fit and marks survive resize");

        c->onKeyboard('c', 0, 0);
        show(*c);
        expect(frame.rings.empty() && blueDots() == 0 && grayDots() == 400, "fit: C clears marks and fit");
    }

    void testFitRejection()
    {
        auto c = newFit();
        leftDown(*c, pixelOf(2, 2));
        leftDown(*c, pixelOf(8, 8));
        std::ostringstream captured;
        auto* previous = std::cerr.rdbuf(captured.rdbuf());
        c->onKeyboard('g', 0, 0);
        std::cerr.rdbuf(previous);
        show(*c);
        expect(frame.rings.empty() && blueDots() == 2, "fit: two points draw no circle and keep the marks");
        expect(captured.str().find("Circle fit unavailable") != std::string::npos, "fit: rejection is reported on stderr");
    }
}

int main()
{
    testRasterInitialAndDraft();
    testRasterRelease();
    testRasterResizeAndInput();
    testRasterLostRelease();
    testFitSelection();
    testFitKeys();
    testFitRejection();
    std::cout << (total - failed) << '/' << total << " canvas checks passed\n";
    return failed == 0 ? 0 : 1;
}
