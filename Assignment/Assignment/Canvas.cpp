
#include "Canvas.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPointPx(double x, double y, double diameter, GLubyte red, GLubyte green, GLubyte blue)
{
    glPushAttrib(GL_POINT_BIT | GL_CURRENT_BIT);
    glPointSize(static_cast<GLfloat>(std::max(1.0, diameter)));
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2d(x + 0.5, _height - y - 0.5);
    glEnd();
    glPopAttrib();
}

void Canvas::drawCirclePx(double x, double y, double radius, double width,
                          GLubyte red, GLubyte green, GLubyte blue)
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(radius) ||
        !std::isfinite(width) || radius < 0.0 || width <= 0.0) {
        return;
    }
    if (radius == 0.0) {
        drawPointPx(x, y, width, red, green, blue);
        return;
    }

    constexpr double pi = 3.14159265358979323846;
    constexpr double fullTurn = 2.0 * pi;
    constexpr double sagitta = 0.25;
    const double halfWidth = width / 2.0;
    const double margin = halfWidth + sagitta;
    const double left = -0.5 - margin;
    const double right = _width - 0.5 + margin;
    const double top = -0.5 - margin;
    const double bottom = _height - 0.5 + margin;
    const bool wide = width > 1.0;
    const double inner = std::max(0.0, radius - halfWidth);
    const double outer = wide ? radius + halfWidth : radius;
    if (!std::isfinite(std::abs(x) + outer) || !std::isfinite(std::abs(y) + outer)) {
        return;
    }

    // Cut at the expanded viewport sides before tessellation. Even a very
    // large circle then draws only the arcs that can contribute to the frame.
    std::array<double, 10> cuts{0.0, fullTurn};
    std::size_t count = 2;
    const auto addCut = [&](double angle) {
        cuts[count++] = angle < 0.0 ? angle + fullTurn : angle;
    };
    for (double edge : {left, right}) {
        const double cosine = (edge - x) / radius;
        if (std::abs(cosine) <= 1.0) {
            const double angle = std::acos(cosine);
            addCut(angle);
            addCut(fullTurn - angle);
        }
    }
    for (double edge : {top, bottom}) {
        const double sine = (edge - y) / radius;
        if (std::abs(sine) <= 1.0) {
            const double angle = std::asin(sine);
            addCut(angle);
            addCut(pi - angle);
        }
    }
    std::sort(cuts.begin(), cuts.begin() + count);
    const double maxStep = std::min(pi / 4.0,
        4.0 * std::asin(std::min(1.0, std::sqrt((sagitta / 2.0) / outer))));

    const auto vertex = [&](double distance, double cosine, double sine) {
        glVertex2d(x + distance * cosine + 0.5, _height - (y + distance * sine) - 0.5);
    };
    glPushAttrib(GL_CURRENT_BIT | GL_LINE_BIT);
    glColor3ub(red, green, blue);
    glLineWidth(1.0f);
    for (std::size_t arc = 1; arc < count; ++arc) {
        const double start = cuts[arc - 1];
        const double sweep = cuts[arc] - start;
        if (sweep <= 0.0) {
            continue;
        }
        const double middle = start + sweep / 2.0;
        const double midX = x + radius * std::cos(middle);
        const double midY = y + radius * std::sin(middle);
        if (midX < left || midX > right || midY < top || midY > bottom) {
            continue;
        }

        const double requested = std::ceil(sweep / maxStep);
        if (!(requested >= 1.0 && requested < std::numeric_limits<int>::max())) {
            continue;
        }
        const int segments = static_cast<int>(requested);
        glBegin(wide ? GL_TRIANGLE_STRIP : GL_LINE_STRIP);
        for (int segment = 0; segment <= segments; ++segment) {
            const double angle = start + sweep * (static_cast<double>(segment) / segments);
            const double cosine = std::cos(angle);
            const double sine = std::sin(angle);
            if (wide) {
                vertex(inner, cosine, sine);
            }
            vertex(outer, cosine, sine);
        }
        glEnd();
    }
    glPopAttrib();
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(int width, int height)
{
    _width = std::max(0, width);
    _height = std::max(0, height);
    glViewport(0, 0, _width, _height);
    if (_width > 0 && _height > 0) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluOrtho2D(0, _width, 0, _height);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }
    onResize(_width, _height);
    refresh();
}

int Canvas::run(std::unique_ptr<Canvas> canvas, int width, int height, const std::string& title)
{
    if (_instance || !canvas || width <= 0 || height <= 0) {
        return EXIT_FAILURE;
    }
    _instance = std::move(canvas);
    if (!_instance->create(width, height, title)) {
        _instance.reset();
        return EXIT_FAILURE;
    }
    glutMainLoop();
    return EXIT_SUCCESS;
}

void GLUTCALLBACK Canvas::displayCallback()
{
    if (_instance->_width > 0 && _instance->_height > 0) {
        _instance->display();
    }
}

void GLUTCALLBACK Canvas::reshapeCallback(int width, int height)
{
    _instance->reshape(width, height);
}

void GLUTCALLBACK Canvas::mouseCallback(int button, int state, int x, int y)
{
    _instance->onMouseButton(button, state, x, y);
}

void GLUTCALLBACK Canvas::motionCallback(int x, int y)
{
    _instance->onMouseMotion(x, y);
}

void GLUTCALLBACK Canvas::keyboardCallback(unsigned char key, int x, int y)
{
    _instance->onKeyboard(key, x, y);
}

bool Canvas::create(int width, int height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glutInitWindowSize(width, height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    if (glutCreateWindow(title.c_str()) <= 0) {
        return false;
    }
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    return true;
}
