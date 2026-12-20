#ifndef LAB7_WINDOW_H
#define LAB7_WINDOW_H

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <string>
#include <functional>

namespace Lab7 {

class Window {
public:
    Window(const std::string& title, int width, int height);
    ~Window();

    bool init();
    void run();
    void close();

    std::function<void()> onInit;
    std::function<void(int width, int height)> onResize;
    std::function<void()> onRender;
    std::function<void(int key, bool isDown)> onKey;
    std::function<void(int screenX, int screenY, int button, bool isDown)> onMouse;
    std::function<void(int screenX, int screenY)> onMouseMove;
    std::function<void(int delta)> onMouseWheel;

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    HWND getHWND() const { return m_hwnd; }
    HDC getHDC() const { return m_hdc; }

private:
    std::string m_title;
    int m_width;
    int m_height;
    bool m_running;

    HWND m_hwnd;
    HDC m_hdc;
    HGLRC m_hrc;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    bool setupPixelFormat();
    bool createGLContext();
    void cleanup();
};

} // namespace Lab7

#endif // LAB7_WINDOW_H
