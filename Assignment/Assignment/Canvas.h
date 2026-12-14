#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis 
//! pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Take ownership of one canvas and enter the event loop after glutInit.
    static int run(std::unique_ptr<Canvas> canvas, int width, int height, const std::string& title);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    virtual void onMouseMotion(int, int) {}
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw with fractional pixel-center coordinates and an explicit size.
    void drawPointPx(double x, double y, double diameter, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a fractional circle with a screen-space stroke.
    void drawCirclePx(double x, double y, double radius, double width,
                      GLubyte red, GLubyte green, GLubyte blue);
    virtual void onResize(int, int) {}
    int _width;
    int _height;
private:
    friend struct CanvasTestAccess;
    bool create(int width, int height, const std::string& title);
    void reshape(int width, int height);
    static void GLUTCALLBACK displayCallback();
    static void GLUTCALLBACK reshapeCallback(int width, int height);
    static void GLUTCALLBACK mouseCallback(int button, int state, int x, int y);
    static void GLUTCALLBACK motionCallback(int x, int y);
    static void GLUTCALLBACK keyboardCallback(unsigned char key, int x, int y);
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
