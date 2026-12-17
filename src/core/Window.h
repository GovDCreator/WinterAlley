#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <unordered_set>

// Thin GLFW wrapper: creates the GL 3.3 core context, loads GLAD and collects input.
class Window {
public:
    Window(int width, int height, const std::string& title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void close();
    void pollEvents();
    void swapBuffers();
    void setTitle(const std::string& title);

    int   width() const  { return fbWidth_; }     // framebuffer size in pixels
    int   height() const { return fbHeight_; }
    float aspect() const { return fbHeight_ > 0 ? static_cast<float>(fbWidth_) / fbHeight_ : 1.0f; }

    bool isKeyDown(int key) const;
    bool wasKeyPressed(int key);                  // edge-triggered, consumed on read
    glm::vec2 consumeMouseDelta();

    bool isMouseDown(int button) const;           // held
    bool wasMousePressed(int button);             // edge-triggered, consumed on read

    std::function<void(int, int)> onResize;       // called with the new framebuffer size

private:
    static void framebufferCallback(GLFWwindow* w, int width, int height);
    static void cursorCallback(GLFWwindow* w, double x, double y);
    static void keyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods);

    GLFWwindow* window_ = nullptr;
    int fbWidth_ = 0, fbHeight_ = 0;
    bool firstMouse_ = true;
    double lastX_ = 0.0, lastY_ = 0.0;
    glm::vec2 mouseDelta_{0.0f};
    std::unordered_set<int> pressed_;
    std::unordered_set<int> mousePressed_;
};
