#include "Window.h"
#include <iostream>

namespace Lab5 {

Window::Window(const std::string& title, int width, int height)
    : m_title(title), m_width(width), m_height(height), m_running(false),
      m_hwnd(NULL), m_hdc(NULL), m_hrc(NULL) {}

Window::~Window() {
    cleanup();
}

bool Window::setupPixelFormat() {
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA,
        32,
        0, 0, 0, 0, 0, 0,
        0,
        0,
        0,
        0, 0, 0, 0,
        24, // 24-bit depth buffer
        8,  // 8-bit stencil buffer
        0,
        PFD_MAIN_PLANE,
        0,
        0, 0, 0
    };

    int pixelFormat = ChoosePixelFormat(m_hdc, &pfd);
    if (!pixelFormat) {
        std::cerr << "Loi: Khong tim thay PixelFormat phu hop!" << std::endl;
        return false;
    }

    if (!SetPixelFormat(m_hdc, pixelFormat, &pfd)) {
        std::cerr << "Loi: Khong the thiet lap PixelFormat!" << std::endl;
        return false;
    }

    return true;
}

bool Window::createGLContext() {
    m_hdc = GetDC(m_hwnd);
    if (!m_hdc) {
        std::cerr << "Loi: Khong the lay Device Context!" << std::endl;
        return false;
    }

    if (!setupPixelFormat()) {
        return false;
    }

    m_hrc = wglCreateContext(m_hdc);
    if (!m_hrc) {
        std::cerr << "Loi: Khong the tao OpenGL Rendering Context!" << std::endl;
        return false;
    }

    if (!wglMakeCurrent(m_hdc, m_hrc)) {
        std::cerr << "Loi: Khong the kich hoat OpenGL Rendering Context!" << std::endl;
        return false;
    }

    return true;
}

void Window::cleanup() {
    if (m_hrc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(m_hrc);
        m_hrc = NULL;
    }

    if (m_hdc && m_hwnd) {
        ReleaseDC(m_hwnd, m_hdc);
        m_hdc = NULL;
    }

    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = NULL;
    }
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Window* window = nullptr;

    if (msg == WM_CREATE) {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = reinterpret_cast<Window*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        window = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (window) {
        return window->handleMessage(hwnd, msg, wParam, lParam);
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT Window::handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE: {
        m_width = LOWORD(lParam);
        m_height = HIWORD(lParam);
        if (onResize) onResize(m_width, m_height);
        return 0;
    }
    case WM_KEYDOWN: {
        if (onKey) onKey(static_cast<int>(wParam), true);
        return 0;
    }
    case WM_KEYUP: {
        if (onKey) onKey(static_cast<int>(wParam), false);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        SetCapture(hwnd);
        if (onMouse) onMouse(LOWORD(lParam), HIWORD(lParam), 0, true);
        return 0;
    }
    case WM_LBUTTONUP: {
        ReleaseCapture();
        if (onMouse) onMouse(LOWORD(lParam), HIWORD(lParam), 0, false);
        return 0;
    }
    case WM_RBUTTONDOWN: {
        if (onMouse) onMouse(LOWORD(lParam), HIWORD(lParam), 1, true);
        return 0;
    }
    case WM_RBUTTONUP: {
        if (onMouse) onMouse(LOWORD(lParam), HIWORD(lParam), 1, false);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (onMouseMove) onMouseMove((short)LOWORD(lParam), (short)HIWORD(lParam));
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        if (onMouseWheel) onMouseWheel(delta);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        if (onRender) onRender();
        SwapBuffers(m_hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        m_running = false;
        PostQuitMessage(0);
        return 0;
    case WM_DESTROY:
        m_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

bool Window::init() {
    WNDCLASSEX wc = {
        sizeof(WNDCLASSEX),
        CS_HREDRAW | CS_VREDRAW | CS_OWNDC,
        WndProc,
        0, 0,
        GetModuleHandle(NULL),
        LoadIcon(NULL, IDI_APPLICATION),
        LoadCursor(NULL, IDC_ARROW),
        (HBRUSH)(COLOR_WINDOW + 1),
        NULL,
        "Lab5OpenGLWindow",
        LoadIcon(NULL, IDI_APPLICATION)
    };

    if (!RegisterClassEx(&wc)) {
        std::cerr << "Loi: Khong the dang ky Window Class!" << std::endl;
        return false;
    }

    RECT rect = { 0, 0, m_width, m_height };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    m_hwnd = CreateWindowEx(
        0,
        "Lab5OpenGLWindow",
        m_title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        NULL, NULL,
        GetModuleHandle(NULL),
        this
    );

    if (!m_hwnd) {
        std::cerr << "Loi: Khong the tao cua so Window!" << std::endl;
        return false;
    }

    if (!createGLContext()) {
        return false;
    }

    if (onInit) onInit();
    return true;
}

void Window::run() {
    m_running = true;
    MSG msg;

    while (m_running) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                m_running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (m_running) {
            if (onRender) onRender();
            SwapBuffers(m_hdc);
        }
    }
}

void Window::close() {
    m_running = false;
    PostQuitMessage(0);
}

} // namespace Lab5
