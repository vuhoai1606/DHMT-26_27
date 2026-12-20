#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <cstdint>
#include "Window.h"
#include "Shading.h"

using namespace Lab7;

// 1: 7.1 Lambert | 2: 7.2 Gouraud | 3: 7.3 Phong
int g_mode = 1;
int g_meshIndex = 0;

std::vector<Mesh> g_meshes;
Camera g_cam;
Light g_light;
Framebuffer g_fb(950, 680);

bool g_isDragging = false;
int g_lastMouseX = 0, g_lastMouseY = 0;

void resetView() {
    g_cam.rotX = 20.0f;
    g_cam.rotY = -30.0f;
    g_cam.distance = 5.2f;
    g_cam.fovScale = 640.0f;
    g_light.pos = Vec3(1.45f, 1.05f, 2.2f);
}

void printMenu() {
    std::cout << "========================================================================\n";
    std::cout << "   LAB 07: CAC THUAT TOAN TO BONG (THEO SLIDE CG.6)                     \n";
    std::cout << "========================================================================\n";
    std::cout << " [1] : 7.1 To bong hang Lambert\n";
    std::cout << " [2] : 7.2 To bong noi suy Gouraud\n";
    std::cout << " [3] : 7.3 To bong noi suy Phong\n";
    std::cout << "------------------------------------------------------------------------\n";
    std::cout << " [Tab]       : Doi vat the 3D (Sphere, Toroid, Cylinder, Cone)\n";
    std::cout << " [Chuot trai]: Keo de xoay vat the 3D\n";
    std::cout << " [Mui ten]   : Di chuyen vi tri nguon sang (X, Y)\n";
    std::cout << " [Cuon chuot]: Phong to / thu nho\n";
    std::cout << " [R]         : Dat lai goc nhin & nguon sang\n";
    std::cout << " [ESC]       : Thoat chuong trinh\n";
    std::cout << "========================================================================\n\n";
}

void updateTitle(Window* win) {
    const char* modeNames[] = {
        "",
        "7.1 To bong hang Lambert",
        "7.2 To bong noi suy Gouraud",
        "7.3 To bong noi suy Phong"
    };
    std::ostringstream ss;
    ss << "LAB 07 | " << modeNames[g_mode]
       << " | " << g_meshes[g_meshIndex].name;
    SetWindowTextA(win->getHWND(), ss.str().c_str());
}

void renderScene(int width, int height) {
    if (g_fb.width != width || g_fb.height != height) {
        g_fb.resize(width, height);
    }

    const Mesh& mesh = g_meshes[g_meshIndex];
    if (g_mode == 1) {
        renderLambert(g_fb, mesh, g_cam, g_light);
    } else if (g_mode == 2) {
        renderGouraud(g_fb, mesh, g_cam, g_light);
    } else {
        renderPhong(g_fb, mesh, g_cam, g_light);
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
    g_meshes.push_back(createSphereMesh());
    g_meshes.push_back(createToroidMesh());
    g_meshes.push_back(createCylinderMesh());
    g_meshes.push_back(createConeMesh());
    resetView();

    Window window("LAB 07 - Cac Thuat Toan To Bong", 950, 680);
    if (!window.init()) {
        std::cerr << "Loi khoi tao cua so OpenGL Lab 7!\n";
        return 1;
    }

    if (argc >= 2 && std::string(argv[1]) == "--screenshot") {
        std::string outDir = (argc >= 3) ? argv[2] : ".";
        CreateDirectoryA(outDir.c_str(), NULL);

        const char* fileNames[] = {
            "",
            "7_1_Lambert.bmp",
            "7_2_Gouraud.bmp",
            "7_3_Phong.bmp"
        };

        int w = window.getWidth(), h = window.getHeight();
        for (int m = 1; m <= 3; ++m) {
            g_mode = m;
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
        renderScene(window.getWidth(), window.getHeight());
    };

    window.onKey = [&](int key, bool isDown) {
        if (!isDown) return;
        if (key >= '1' && key <= '3') {
            g_mode = key - '0';
            updateTitle(&window);
            return;
        }
        const float lightStep = 0.4f;
        switch (key) {
        case VK_TAB:
            g_meshIndex = (g_meshIndex + 1) % static_cast<int>(g_meshes.size());
            updateTitle(&window);
            break;
        case VK_LEFT:  g_light.pos.x -= lightStep; break;
        case VK_RIGHT: g_light.pos.x += lightStep; break;
        case VK_UP:    g_light.pos.y += lightStep; break;
        case VK_DOWN:  g_light.pos.y -= lightStep; break;
        case 'R':
            resetView();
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
