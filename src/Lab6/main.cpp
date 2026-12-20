#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <cstdint>
#include "Window.h"
#include "HiddenSurface.h"

using namespace Lab6;

// 1: 6.1 Back-face | 2: 6.2 Deep-buffer | 3: 6.3 Deep-sorting
int g_mode = 1;
int g_sceneIndex = 0;
bool g_showEdges = true;

std::vector<Scene3D> g_scenes;
Camera g_cam;
Framebuffer g_fb(950, 680);

bool g_isDragging = false;
int g_lastMouseX = 0, g_lastMouseY = 0;
int g_visFaces = 0, g_totalFaces = 0;

void resetViewForMode(int mode) {
    g_cam.rotX = 25.0f;
    g_cam.rotY = -35.0f;
    g_cam.distance = (mode == 3) ? 6.2f : 5.5f;
    g_cam.fovScale = 600.0f;
}

void printMenu() {
    std::cout << "========================================================================\n";
    std::cout << "   LAB 06: THUAT TOAN KHU DUONG, MAT KHUAT (THEO SLIDE CG.6)            \n";
    std::cout << "========================================================================\n";
    std::cout << " [1] : 6.1 Thuat toan Back-face\n";
    std::cout << " [2] : 6.2 Thuat toan Deep-buffer (Z-buffer)\n";
    std::cout << " [3] : 6.3 Thuat toan Deep-sorting (Painter's Algorithm)\n";
    std::cout << "------------------------------------------------------------------------\n";
    std::cout << " [Tab]       : Doi mo hinh / khung canh 3D\n";
    std::cout << " [W]         : Bat / tat vien canh da giac\n";
    std::cout << " [Chuot trai]: Keo de xoay vat the 3D\n";
    std::cout << " [Cuon chuot]: Phong to / thu nho\n";
    std::cout << " [R]         : Dat lai goc nhin mac dinh\n";
    std::cout << " [ESC]       : Thoat chuong trinh\n";
    std::cout << "========================================================================\n\n";
}

void updateTitle(Window* win) {
    const char* modeNames[] = {
        "",
        "6.1 Back-face",
        "6.2 Deep-buffer (Z-buffer)",
        "6.3 Deep-sorting (Painter)"
    };
    std::ostringstream ss;
    ss << "LAB 06 | " << modeNames[g_mode]
       << " | " << g_scenes[g_sceneIndex].name;
    if (g_mode == 1) {
        ss << " | Mat hien thi: " << g_visFaces << "/" << g_totalFaces;
    }
    SetWindowTextA(win->getHWND(), ss.str().c_str());
}

void renderScene(int width, int height) {
    if (g_fb.width != width || g_fb.height != height) {
        g_fb.resize(width, height);
    }

    const Scene3D& scene = g_scenes[g_sceneIndex];
    if (g_mode == 1) {
        renderBackFace(g_fb, scene, g_cam, g_showEdges, g_visFaces, g_totalFaces);
    } else if (g_mode == 2) {
        renderDeepBuffer(g_fb, scene, g_cam, g_showEdges);
    } else {
        renderDeepSorting(g_fb, scene, g_cam, g_showEdges);
    }

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)width, 0.0, (GLdouble)height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    g_fb.renderGL();
}

bool saveFrameToBMP(const std::string& filepath, int width, int height) {
    int rowSize = ((width * 3 + 3) / 4) * 4;
    int dataSize = rowSize * height;

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    std::vector<unsigned char> rgb(width * height * 3);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());

    std::vector<unsigned char> pixels(dataSize, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int srcIdx = (y * width + x) * 3;
            int dstIdx = y * rowSize + x * 3;
            pixels[dstIdx + 0] = rgb[srcIdx + 2];
            pixels[dstIdx + 1] = rgb[srcIdx + 1];
            pixels[dstIdx + 2] = rgb[srcIdx + 0];
        }
    }

#pragma pack(push, 1)
    struct BMPHeader {
        uint16_t bfType = 0x4D42;
        uint32_t bfSize;
        uint16_t bfReserved1 = 0;
        uint16_t bfReserved2 = 0;
        uint32_t bfOffBits = 54;
        uint32_t biSize = 40;
        int32_t  biWidth;
        int32_t  biHeight;
        uint16_t biPlanes = 1;
        uint16_t biBitCount = 24;
        uint32_t biCompression = 0;
        uint32_t biSizeImage;
        int32_t  biXPelsPerMeter = 2835;
        int32_t  biYPelsPerMeter = 2835;
        uint32_t biClrUsed = 0;
        uint32_t biClrImportant = 0;
    } header;
#pragma pack(pop)

    header.bfSize = 54 + dataSize;
    header.biWidth = width;
    header.biHeight = height;
    header.biSizeImage = dataSize;

    std::ofstream f(filepath, std::ios::binary);
    if (!f.is_open()) return false;
    f.write(reinterpret_cast<const char*>(&header), sizeof(header));
    f.write(reinterpret_cast<const char*>(pixels.data()), dataSize);
    return true;
}

int main(int argc, char* argv[]) {
    g_scenes.push_back(createCubeScene());         // 0: phù hợp Back-face
    g_scenes.push_back(createIntersectingScene()); // 1: phù hợp Deep-buffer
    g_scenes.push_back(createMultiObjectScene());  // 2: phù hợp Deep-sorting
    resetViewForMode(1);

    Window window("LAB 06 - Khu Duong, Mat Khuat", 950, 680);
    if (!window.init()) {
        std::cerr << "Loi khoi tao cua so OpenGL Lab 6!\n";
        return 1;
    }

    if (argc >= 2 && std::string(argv[1]) == "--screenshot") {
        std::string outDir = (argc >= 3) ? argv[2] : ".";
        CreateDirectoryA(outDir.c_str(), NULL);

        const char* fileNames[] = {
            "",
            "6_1_Backface.bmp",
            "6_2_DeepBuffer.bmp",
            "6_3_DeepSorting.bmp"
        };

        int w = window.getWidth(), h = window.getHeight();
        for (int m = 1; m <= 3; ++m) {
            g_mode = m;
            g_sceneIndex = m - 1;
            resetViewForMode(m);
            renderScene(w, h);
            SwapBuffers(window.getHDC());
            std::string path = outDir + "/" + fileNames[m];
            if (saveFrameToBMP(path, w, h)) {
                std::cout << "[OK] Da chup: " << fileNames[m] << "\n";
            } else {
                std::cerr << "[LOI] Khong the luu: " << fileNames[m] << "\n";
            }
        }
        return 0;
    }

    printMenu();

    window.onResize = [&](int w, int h) {
        g_fb.resize(w, h);
    };

    window.onRender = [&]() {
        int prevVis = g_visFaces;
        renderScene(window.getWidth(), window.getHeight());
        if (g_mode == 1 && g_visFaces != prevVis) {
            updateTitle(&window);
        }
    };

    window.onKey = [&](int key, bool isDown) {
        if (!isDown) return;
        if (key >= '1' && key <= '3') {
            g_mode = key - '0';
            g_sceneIndex = g_mode - 1;
            resetViewForMode(g_mode);
            updateTitle(&window);
            return;
        }
        switch (key) {
        case VK_TAB:
            g_sceneIndex = (g_sceneIndex + 1) % static_cast<int>(g_scenes.size());
            updateTitle(&window);
            break;
        case 'W':
            g_showEdges = !g_showEdges;
            break;
        case 'R':
            resetViewForMode(g_mode);
            break;
        case VK_ESCAPE:
            window.close();
            break;
        }
    };

    window.onMouse = [&](int screenX, int screenY, int button, bool isDown) {
        if (button == 0) {
            g_isDragging = isDown;
            g_lastMouseX = screenX;
            g_lastMouseY = screenY;
        }
    };

    window.onMouseMove = [&](int screenX, int screenY) {
        if (g_isDragging) {
            g_cam.rotY += (screenX - g_lastMouseX) * 0.45f;
            g_cam.rotX += (screenY - g_lastMouseY) * 0.45f;
            g_lastMouseX = screenX;
            g_lastMouseY = screenY;
            updateTitle(&window);
        }
    };

    window.onMouseWheel = [&](int delta) {
        g_cam.distance -= (delta / 120.0f) * 0.35f;
        if (g_cam.distance < 2.5f) g_cam.distance = 2.5f;
        if (g_cam.distance > 18.0f) g_cam.distance = 18.0f;
    };

    renderScene(window.getWidth(), window.getHeight());
    updateTitle(&window);
    window.run();
    return 0;
}
