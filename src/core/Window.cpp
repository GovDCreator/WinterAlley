#include "core/Window.h"

#include <stdexcept>

Window::Window(int width, int height, const std::string& title)
{
    if (!glfwInit())
        throw std::runtime_error("Failed to initialise GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    window_ = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("Failed to create the GLFW window (OpenGL 3.3 required)");
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        throw std::runtime_error("Failed to load OpenGL functions (GLAD)");

    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferCallback);
    glfwSetCursorPosCallback(window_, cursorCallback);
    glfwSetKeyCallback(window_, keyCallback);
    glfwSetMouseButtonCallback(window_, mouseButtonCallback);
    glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwGetFramebufferSize(window_, &fbWidth_, &fbHeight_);
}

Window::~Window()
{
    if (window_) glfwDestroyWindow(window_);
    glfwTerminate();
}

bool Window::shouldClose() const { return glfwWindowShouldClose(window_) != 0; }
void Window::close() { glfwSetWindowShouldClose(window_, GLFW_TRUE); }
void Window::pollEvents() { glfwPollEvents(); }
void Window::swapBuffers() { glfwSwapBuffers(window_); }
void Window::setTitle(const std::string& title) { glfwSetWindowTitle(window_, title.c_str()); }

bool Window::isKeyDown(int key) const { return glfwGetKey(window_, key) == GLFW_PRESS; }

bool Window::wasKeyPressed(int key)
{
    auto it = pressed_.find(key);
    if (it == pressed_.end()) return false;
    pressed_.erase(it);
    return true;
}

bool Window::isMouseDown(int button) const { return glfwGetMouseButton(window_, button) == GLFW_PRESS; }

bool Window::wasMousePressed(int button)
{
    auto it = mousePressed_.find(button);
    if (it == mousePressed_.end()) return false;
    mousePressed_.erase(it);
    return true;
}

glm::vec2 Window::consumeMouseDelta()
{
    glm::vec2 d = mouseDelta_;
    mouseDelta_ = glm::vec2(0.0f);
    return d;
}

void Window::framebufferCallback(GLFWwindow* w, int width, int height)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    self->fbWidth_ = width;
    self->fbHeight_ = height;
    if (self->onResize && width > 0 && height > 0) self->onResize(width, height);
}

void Window::cursorCallback(GLFWwindow* w, double x, double y)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (self->firstMouse_) {
        self->lastX_ = x;
        self->lastY_ = y;
        self->firstMouse_ = false;
    }
    self->mouseDelta_.x += static_cast<float>(x - self->lastX_);
    self->mouseDelta_.y += static_cast<float>(self->lastY_ - y);   // up is positive
    self->lastX_ = x;
    self->lastY_ = y;
}

void Window::keyCallback(GLFWwindow* w, int key, int, int action, int)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (action == GLFW_PRESS) self->pressed_.insert(key);
}

void Window::mouseButtonCallback(GLFWwindow* w, int button, int action, int)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (action == GLFW_PRESS) self->mousePressed_.insert(button);
}
