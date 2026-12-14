#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>

// The supplied glut.h is the Windows GLUT 3.7 header. On other platforms use the system GLUT.
#ifdef _WIN32
#include "glut.h"
#else
#include <GL/glut.h>
#endif

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis 
//! pointing right and the Y axis pointing down.
//!
//! Changes relative to the supplied skeleton (everything else is untouched):
//!  * onMouseMotion(): new virtual handler, forwarded from glutMotionFunc() (needed for dragging).
//!  * drawPointEx(), drawCircleEx(), drawEllipseEx(), drawText(): sub-pixel, line-width aware
//!    drawing helpers. The original drawPoint()/drawCircle() only accept integer arguments and
//!    cannot draw thick lines, which the assignment requires.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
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
    //! Receive and process mouse motion events while at least one mouse button is held down.
    //! The default implementation ignores the event so existing subclasses keep working.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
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
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);

    //! Draw a point with floating point position and an explicit size, restoring the default
    //! point size afterwards. Uses the same pixel-center convention as drawPoint().
    //! \param size     Point diameter in pixels.
    void drawPointEx(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue, GLfloat size);
    //! Draw a circle with floating point center/radius and an explicit line width, restoring the
    //! default line width afterwards. The number of segments grows with the radius so that large
    //! circles stay smooth. Non-finite or non-positive radii are ignored.
    //! \param lineWidth Line width in pixels.
    void drawCircleEx(double cx, double cy, double radius,
                      GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth);
    //! Draw a (possibly rotated) ellipse outline using a line loop.
    //! \param semiMajor Half length of the first axis in pixels.
    //! \param semiMinor Half length of the second axis in pixels.
    //! \param rotation  Rotation of the first axis in radians, measured from the canvas X axis
    //!                  towards the canvas Y axis (i.e. clockwise on screen because Y points down).
    void drawEllipseEx(double cx, double cy, double semiMajor, double semiMinor, double rotation,
                       GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth);
    //! Draw a line of text with its baseline starting at the given canvas position.
    void drawText(int x, int y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
    static const GLfloat kDefaultPointSize;
    static const GLfloat kDefaultLineWidth;
};

#endif // Canvas_h
