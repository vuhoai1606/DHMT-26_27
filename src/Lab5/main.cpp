#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <cstdint>
#include "Window.h"
#include "CurvesSurfaces.h"

using namespace Lab5;

// =========================================================================
// TRẠNG THÁI HIỂN THỊ CÁC MỤC THEO ĐỀ BÀI LAB 5
// =========================================================================
// 1: 5.1 Cylinder | 2: 5.1 Cone
// 3: 5.2 Sphere   | 4: 5.2 Ellipsoid | 5: 5.2 Hyperboloid | 6: 5.2 Toroid
// 7: 5.3 Duong cong Bezier | 8: 5.4 Mat cong Bezier
int g_mode = 1;

// Góc nhìn camera & zoom
float g_rotX = 25.0f;
float g_rotY = -35.0f;
float g_zoom = 6.0f;

// Tương tác chuột xoay
bool g_isDragging = false;
int g_lastMouseX = 0, g_lastMouseY = 0;

// Điểm kiểm soát cho 5.3 Đường cong Bezier (5 điểm)
std::vector<Point3D> g_curvePoints = {
    Point3D(-2.0f, -1.0f,  0.0f),
    Point3D(-1.0f,  1.8f,  0.5f),
    Point3D( 0.0f, -1.8f, -0.5f),
    Point3D( 1.0f,  1.5f,  0.3f),
    Point3D( 2.0f, -0.5f,  0.0f)
};
int g_selectedCurvePt = 0;

// Lưới 4x4 điểm kiểm soát cho 5.4 Mặt cong Bezier (bậc 3x3)
std::vector<std::vector<Point3D>> g_patchPoints(4, std::vector<Point3D>(4));
int g_selPatchU = 1, g_selPatchV = 1;

void resetControlPoints() {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            g_patchPoints[i][j] = Point3D(-1.5f + i * 1.0f, -1.5f + j * 1.0f, 0.0f);
        }
    }
    g_patchPoints[1][1].z =  1.5f;
    g_patchPoints[1][2].z = -1.0f;
    g_patchPoints[2][1].z = -1.2f;
    g_patchPoints[2][2].z =  1.5f;

    g_rotX = 25.0f;
    g_rotY = -35.0f;
    g_zoom = 6.0f;
}

void printMenu() {
    std::cout << "========================================================================\n";
    std::cout << "   LAB 05: VE CAC DUONG, MAT CONG (THEO SLIDE CG.5)                     \n";
    std::cout << "========================================================================\n";
    std::cout << " [1] : 5.1 Mat tru (Cylinder - Slide 22, 23)\n";
    std::cout << " [2] : 5.1 Mat non (Cone - Slide 24, 25)\n";
    std::cout << " [3] : 5.2 Mat cau (Sphere - Slide 27, 28)\n";
    std::cout << " [4] : 5.2 Mat Ellipsoid (Slide 29)\n";
    std::cout << " [5] : 5.2 Mat Hypeboloid (Slide 29)\n";
    std::cout << " [6] : 5.2 Mat xuyen (Toroid - Slide 29)\n";
    std::cout << " [7] : 5.3 Duong cong Bezier (Slide 13-15)\n";
    std::cout << " [8] : 5.4 Mat cong Bezier luoi 4x4 (Slide 11)\n";
    std::cout << "------------------------------------------------------------------------\n";
    std::cout << " [Chuot trai]: Keo de xoay vat the 3D\n";
    std::cout << " [Cuon chuot]: Phong to / thu nho (Zoom)\n";
    std::cout << " [Tab]       : Chon diem kiem soat Bezier (Che do 7 va 8)\n";
    std::cout << " [Mui ten]   : Di chuyen diem kiem soat theo truc X va Y\n";
    std::cout << " [PgUp/PgDn] : Di chuyen diem kiem soat theo truc Z\n";
    std::cout << " [R]         : Dat lai vi tri ban dau\n";
    std::cout << " [ESC]       : Thoat chuong trinh\n";
    std::cout << "========================================================================\n\n";
}

void updateTitle(Window* win) {
    const char* names[] = {
        "",
        "5.1 Cylinder (Mat tru)",
        "5.1 Cone (Mat non)",
        "5.2 Sphere (Mat cau)",
        "5.2 Ellipsoid",
        "5.2 Hypeboloid",
        "5.2 Toroid (Mat xuyen)",
        "5.3 Duong cong Bezier",
        "5.4 Mat cong Bezier"
    };

    std::ostringstream ss;
    ss << "LAB 05 | " << names[g_mode];
    if (g_mode == 7) {
        ss << " | Diem chon: " << (g_selectedCurvePt + 1) << "/" << g_curvePoints.size();
    } else if (g_mode == 8) {
        ss << " | Diem chon: (" << (g_selPatchU + 1) << ", " << (g_selPatchV + 1) << ")";
    }

    SetWindowTextA(win->getHWND(), ss.str().c_str());
}

void render(int width, int height) {
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(0, 0, width, height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

    // Phép chiếu phối cảnh (Slide 31)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)aspect, 0.1, 100.0);

    // Hệ quan sát (Slide 31)
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -g_zoom);
    glRotatef(g_rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(g_rotY, 0.0f, 1.0f, 0.0f);

    glEnable(GL_DEPTH_TEST);

    // Trục toạ độ Oxyz
    DrawAxes(2.5f);

    // Vẽ vật thể tương ứng theo phương pháp đường đồng mức u, v (Slide 30, 31)
    switch (g_mode) {
    case 1: DrawCylinder(1.2f, 2.4f); break;
    case 2: DrawCone(1.4f, 2.4f); break;
    case 3: DrawSphere(1.5f); break;
    case 4: DrawEllipsoid(2.0f, 1.3f, 0.9f); break;
    case 5: DrawHyperboloid(); break;
    case 6: DrawToroid(1.5f, 0.55f); break;
    case 7: DrawBezierCurve(g_curvePoints, g_selectedCurvePt); break;
    case 8: DrawBezierSurface(g_patchPoints, g_selPatchU, g_selPatchV); break;
    }
}

// Lưu màn hình OpenGL ra file BMP
bool saveFrameToBMP(const std::string& filepath, int width, int height) {
    int rowSize = ((width * 3 + 3) / 4) * 4;
    int dataSize = rowSize * height;

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    std::vector<unsigned char> rgb(width * height * 3);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());

    std::vector<unsigned char> pixels(dataSize, 0);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int srcIdx = (y * width + x) * 3;
            int dstIdx = y * rowSize + x * 3;
            pixels[dstIdx + 0] = rgb[srcIdx + 2]; // B
            pixels[dstIdx + 1] = rgb[srcIdx + 1]; // G
            pixels[dstIdx + 2] = rgb[srcIdx + 0]; // R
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
    resetControlPoints();

    Window window("LAB 05 - Ve Cac Duong, Mat Cong", 950, 680);
    if (!window.init()) {
        std::cerr << "Loi khoi tao cua so OpenGL!\n";
        return 1;
    }

    // Nếu chạy với cờ --screenshot để chụp tự động kết quả
    if (argc >= 2 && std::string(argv[1]) == "--screenshot") {
        std::string outDir = (argc >= 3) ? argv[2] : ".";
        CreateDirectoryA(outDir.c_str(), NULL);

        const char* fileNames[] = {
            "",
            "5_1_Cylinder.bmp",
            "5_1_Cone.bmp",
            "5_2_Sphere.bmp",
            "5_2_Ellipsoid.bmp",
            "5_2_Hyperboloid.bmp",
            "5_2_Toroid.bmp",
            "5_3_Bezier_Curve.bmp",
            "5_4_Bezier_Surface.bmp"
        };

        int w = window.getWidth(), h = window.getHeight();
        for (int m = 1; m <= 8; m++) {
            g_mode = m;
            render(w, h);
            SwapBuffers(window.getHDC());
            std::string path = outDir + "/" + fileNames[m];
            if (saveFrameToBMP(path, w, h)) {
                std::cout << "[OK] Da chup anh man hinh: " << fileNames[m] << "\n";
            } else {
                std::cerr << "[LOI] Khong the luu: " << fileNames[m] << "\n";
            }
        }
        return 0;
    }

    printMenu();

    window.onResize = [&](int w, int h) {
        glViewport(0, 0, w, h);
    };

    window.onRender = [&]() {
        render(window.getWidth(), window.getHeight());
    };

    window.onKey = [&](int key, bool isDown) {
        if (!isDown) return;

        const float step = 0.15f;

        // Phím 1..8 chọn đúng các bài của Lab 5
        if (key >= '1' && key <= '8') {
            g_mode = key - '0';
            updateTitle(&window);
            return;
        }

        switch (key) {
        case 'R':
            resetControlPoints();
            updateTitle(&window);
            break;

        case VK_TAB:
            if (g_mode == 7) {
                g_selectedCurvePt = (g_selectedCurvePt + 1) % (int)g_curvePoints.size();
            } else if (g_mode == 8) {
                g_selPatchV++;
                if (g_selPatchV >= 4) {
                    g_selPatchV = 0;
                    g_selPatchU = (g_selPatchU + 1) % 4;
                }
            }
            updateTitle(&window);
            break;

        case VK_LEFT:
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].x -= step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].x -= step;
            break;
        case VK_RIGHT:
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].x += step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].x += step;
            break;
        case VK_UP:
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].y += step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].y += step;
            break;
        case VK_DOWN:
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].y -= step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].y -= step;
            break;
        case VK_PRIOR: // Page Up
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].z += step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].z += step;
            break;
        case VK_NEXT: // Page Down
            if (g_mode == 7) g_curvePoints[g_selectedCurvePt].z -= step;
            else if (g_mode == 8) g_patchPoints[g_selPatchU][g_selPatchV].z -= step;
            break;

        case VK_ESCAPE:
            window.close();
            break;
        }
    };

    window.onMouse = [&](int screenX, int screenY, int button, bool isDown) {
        if (button == 0) { // Chuột trái
            g_isDragging = isDown;
            g_lastMouseX = screenX;
            g_lastMouseY = screenY;
        }
    };

    window.onMouseMove = [&](int screenX, int screenY) {
        if (g_isDragging) {
            g_rotY += (screenX - g_lastMouseX) * 0.45f;
            g_rotX += (screenY - g_lastMouseY) * 0.45f;
            g_lastMouseX = screenX;
            g_lastMouseY = screenY;
        }
    };

    window.onMouseWheel = [&](int delta) {
        g_zoom -= (delta / 120.0f) * 0.4f;
        if (g_zoom < 2.0f) g_zoom = 2.0f;
        if (g_zoom > 25.0f) g_zoom = 25.0f;
    };

    updateTitle(&window);
    window.run();

    return 0;
}
