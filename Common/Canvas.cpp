
#include "Canvas.h"
#include <cmath>
#include <algorithm>

std::unique_ptr<Canvas> Canvas::_instance;
const GLfloat Canvas::kDefaultPointSize = 10.0f;
const GLfloat Canvas::kDefaultLineWidth = 1.3f;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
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

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * std::atan2(0.0f, -1.0f) / numSlices;
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle), cy + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawPointEx(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue, GLfloat size)
{
    glPointSize(size);
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2d(cx + 0.5, (_height - cy) + 0.5);
    glEnd();
    glPointSize(kDefaultPointSize);
}

void Canvas::drawCircleEx(double cx, double cy, double radius,
                          GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    // A circle is an ellipse with equal axes; one code path keeps the segment logic in one place.
    drawEllipseEx(cx, cy, radius, radius, 0.0, red, green, blue, lineWidth);
}

void Canvas::drawEllipseEx(double cx, double cy, double semiMajor, double semiMinor, double rotation,
                           GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    static const double kTwoPi = 6.283185307179586476925286766559;
    static const int kMinSegments = 72;    // same smoothness as the original drawCircle()
    static const int kMaxSegments = 720;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(semiMajor) ||
        !std::isfinite(semiMinor) || !std::isfinite(rotation) ||
        semiMajor <= 0.0 || semiMinor <= 0.0) {
        return;
    }
    // Roughly one segment per two pixels of circumference-ish length, clamped to a sane range.
    const double largest = std::max(semiMajor, semiMinor);
    const int segments = std::max(kMinSegments, std::min(kMaxSegments, static_cast<int>(largest)));
    const double cosR = std::cos(rotation);
    const double sinR = std::sin(rotation);
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const double t = kTwoPi * i / segments;
        const double ex = semiMajor * std::cos(t);
        const double ey = semiMinor * std::sin(t);
        const double px = cx + ex * cosR - ey * sinR;     // canvas coordinates (Y down)
        const double py = cy + ex * sinR + ey * cosR;
        glVertex2d(px + 0.5, (_height - py) + 0.5);       // flip into OpenGL coordinates
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::drawText(int x, int y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glRasterPos2i(x, static_cast<GLint>(_height) - y);
    for (std::string::size_type i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

// Forwards mouse-motion events (mouse moved while a button is pressed) to the canvas.
void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(kDefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
