#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include "Window.h"
#include "Model3D.h"
#include "ViewingTransform.h"
#include "Renderer.h"

using namespace Lab4;

// Danh sách các vật thể mẫu từ slide CG.4
std::vector<Model3D> g_models;
int g_currentModelIndex = 0;

ViewingTransform g_viewTransform;
Renderer g_renderer;

// Thông số tương tác chuột
bool g_isMouseLeftDown = false;
int g_lastMouseX = 0, g_lastMouseY = 0;
float g_zoomScale = 140.0f;

void printMenu() {
    std::cout << "========================================================================\n";
    std::cout << "   LAB 04: QUAN SAT VAT THE 3D (HE QUAN SAT & PHEP CHIEU)               \n";
    std::cout << "========================================================================\n";
    std::cout << " [1]      : Che do 4.1 - Mo hinh KHUNG KET NOI (WireFrame: Dinh + Canh)\n";
    std::cout << " [2]      : Che do 4.2 - Mo hinh MAT DA GIAC (Polygon Mesh: To mau)\n";
    std::cout << " [3]      : Che do 4.3 - KET HOP (To mat da giac + Vien khung ket noi)\n";
    std::cout << " [P]      : Chuyen PHEP CHIEU (Song song <-> Phoi canh)\n";
    std::cout << " [Mui ten]: Xoay goc quan sat (theta: trai/phai, phi: len/xuong)\n";
    std::cout << " [Chuot]  : Keo chuot trai de xoay vat the tu do, cuon chuot de Zoom\n";
    std::cout << " [R] / [F]: Thay doi DIEM NHIN R (nhin xa / gan)\n";
    std::cout << " [+] / [-]: PHONG TO / THU NHO vat the (khoang cach man chieu D)\n";
    std::cout << " [Tab]    : Chuyen qua lai giua cac vat the 3D khac nhau\n";
    std::cout << " [O]      : Mo file vat the 3D (.txt) bat ky tu may tinh\n";
    std::cout << " [M]      : In ma tran he quan sat T = A*B*C*D ra Console\n";
    std::cout << " [Home]   : Dat lai camera mac dinh\n";
    std::cout << " [ESC]    : Thoat chuong trinh\n";
    std::cout << "========================================================================\n\n";
}

// Tự động thích ứng kích thước hiển thị cho bất kỳ vật thể nào
void autoFitCurrentModel() {
    Model3D& m = g_models[g_currentModelIndex];
    float r = m.radius;
    if (r < 0.1f) r = 1.0f;

    // Thiết lập R, D và scale theo tỷ lệ bán kính của vật thể
    g_viewTransform.setDistanceR(r * 3.8f);
    g_viewTransform.setDistanceD(r * 2.8f);
    g_zoomScale = 140.0f / r;
}

void initModels() {
    g_models.clear();
    g_models.push_back(createHouseSlide21());   // 1. Ngôi nhà Slide 21
    g_models.push_back(createPrismSlide25());   // 2. Lăng trụ tam giác Slide 25
    g_models.push_back(createCubeSlide17());    // 3. Khối lập phương Slide 17
    g_models.push_back(createPyramidSlide17()); // 4. Khối chóp Slide 17
    g_models.push_back(createLShapeSlide22());  // 5. Khối chữ L Slide 22
    g_currentModelIndex = 0;
    autoFitCurrentModel();
}

void updateTitle(Window* win) {
    const Model3D& curM = g_models[g_currentModelIndex];
    std::string modeStr = (g_renderer.getRenderMode() == RenderMode::WIREFRAME) ? "Khung Day" :
                          (g_renderer.getRenderMode() == RenderMode::POLYGON_MESH) ? "Mat Da Giac" : "Ket Hop";

    std::ostringstream ss;
    ss << "LAB 04 | " << curM.name
       << " | Che do: " << modeStr
       << " | Chieu: " << (g_viewTransform.getProjectionType() == ProjectionType::PERSPECTIVE ? "Phoi Canh" : "Song Song")
       << " | theta=" << (int)g_viewTransform.getThetaDeg() << ", phi=" << (int)g_viewTransform.getPhiDeg()
       << " | R=" << std::fixed << std::setprecision(1) << g_viewTransform.getR()
       << " | D=" << std::fixed << std::setprecision(1) << g_viewTransform.getD();

    SetWindowTextA(win->getHWND(), ss.str().c_str());
}

int main() {
    printMenu();
    initModels();

    Window window("LAB 04 - Quan Sat Vat The 3D", 1000, 700);

    if (!window.init()) {
        std::cerr << "Loi khoi tao cua so OpenGL Lab 4!\n";
        return 1;
    }

    std::cout << ">>> Khoi tao moi truong do hoa thanh cong!\n";
    std::cout << ">>> Dang quan sat: " << g_models[g_currentModelIndex].name << "\n\n";

    window.onResize = [&](int w, int h) {
        glViewport(0, 0, w, h);
    };

    window.onRender = [&]() {
        g_renderer.renderScene(
            window.getWidth(), window.getHeight(),
            g_models[g_currentModelIndex],
            g_viewTransform,
            g_zoomScale
        );
    };

    window.onKey = [&](int key, bool isDown) {
        if (!isDown) return;

        switch (key) {
        // [1] Khung kết nối 4.1
        case '1':
            g_renderer.setRenderMode(RenderMode::WIREFRAME);
            std::cout << "-> Che do [4.1]: Khung ket noi (WireFrame)\n";
            updateTitle(&window);
            break;

        // [2] Mặt đa giác 4.2
        case '2':
            g_renderer.setRenderMode(RenderMode::POLYGON_MESH);
            std::cout << "-> Che do [4.2]: Mat da giac (Polygon Mesh)\n";
            updateTitle(&window);
            break;

        // [3] Kết hợp cả 2
        case '3':
            g_renderer.setRenderMode(RenderMode::HYBRID);
            std::cout << "-> Che do [4.3]: Ket hop (Mat da giac + Vien khung ket noi)\n";
            updateTitle(&window);
            break;

        // [P] Đổi phép chiếu song song <-> phối cảnh
        case 'P':
            g_viewTransform.toggleProjectionType();
            std::cout << "-> Phep chieu: " << g_viewTransform.getProjectionName() << "\n";
            updateTitle(&window);
            break;

        // Thay đổi góc quan sát theta (xoay trong mặt phẳng XY)
        case VK_LEFT:
        case 'A':
            g_viewTransform.addAngles(-5.0f, 0.0f);
            updateTitle(&window);
            break;
        case VK_RIGHT:
        case 'D':
            g_viewTransform.addAngles(5.0f, 0.0f);
            updateTitle(&window);
            break;

        // Thay đổi góc quan sát phi (xoay lên/xuống)
        case VK_UP:
        case 'W':
            g_viewTransform.addAngles(0.0f, 5.0f);
            updateTitle(&window);
            break;
        case VK_DOWN:
        case 'S':
            g_viewTransform.addAngles(0.0f, -5.0f);
            updateTitle(&window);
            break;

        // Thay đổi khoảng cách điểm nhìn R (quan sát xa/gần)
        case 'R':
            g_viewTransform.addDistanceR(0.5f);
            std::cout << "-> Diem nhin R = " << g_viewTransform.getR() << "\n";
            updateTitle(&window);
            break;
        case 'F':
            g_viewTransform.addDistanceR(-0.5f);
            std::cout << "-> Diem nhin R = " << g_viewTransform.getR() << "\n";
            updateTitle(&window);
            break;

        // Phóng to / Thu nhỏ (mặt phẳng chiếu D)
        case VK_OEM_PLUS:
        case VK_ADD:
            g_viewTransform.addDistanceD(0.4f);
            g_zoomScale *= 1.1f;
            std::cout << "-> Phong to: D = " << g_viewTransform.getD() << "\n";
            updateTitle(&window);
            break;
        case VK_OEM_MINUS:
        case VK_SUBTRACT:
            g_viewTransform.addDistanceD(-0.4f);
            g_zoomScale /= 1.1f;
            std::cout << "-> Thu nho: D = " << g_viewTransform.getD() << "\n";
            updateTitle(&window);
            break;

        // [Tab] Đổi sang vật thể khác
        case VK_TAB:
            g_currentModelIndex = (g_currentModelIndex + 1) % (int)g_models.size();
            autoFitCurrentModel();
            std::cout << "-> Doi vat the: " << g_models[g_currentModelIndex].name << "\n";
            updateTitle(&window);
            break;

        // [O] Mở file mô hình tuỳ chọn
        case 'O': {
            std::cout << "\n>>> Nhap duong dan file mo hinh 3D (.txt) (vi du: src/Lab4/model_house_slide21.txt): ";
            std::string filePath;
            std::cin >> filePath;
            Model3D customM;
            if (loadModelFromFile(filePath, customM)) {
                g_models.push_back(customM);
                g_currentModelIndex = (int)g_models.size() - 1;
                autoFitCurrentModel();
                std::cout << "[THANH CONG] Da nạp vat the: " << customM.name << "\n\n";
                updateTitle(&window);
            } else {
                std::cerr << "[THAT BAI] Khong the doc file: " << filePath << "\n\n";
            }
            break;
        }

        // [M] In ma trận T ra console
        case 'M':
            g_viewTransform.printDetailedMatrices(std::cout);
            break;

        // [Home] Reset góc nhìn
        case VK_HOME:
            g_viewTransform.reset();
            autoFitCurrentModel();
            std::cout << "-> Da reset ve goc nhin mac dinh!\n";
            updateTitle(&window);
            break;

        case VK_ESCAPE:
            window.close();
            break;
        }
    };

    window.onMouse = [&](int x, int y, int button, bool isDown) {
        if (button == 0) { // Chuột trái
            g_isMouseLeftDown = isDown;
            if (isDown) { g_lastMouseX = x; g_lastMouseY = y; }
        }
    };

    window.onMouseMove = [&](int x, int y) {
        if (g_isMouseLeftDown) {
            int dx = x - g_lastMouseX;
            int dy = y - g_lastMouseY;
            g_viewTransform.addAngles((float)dx * 0.4f, (float)dy * 0.4f);
            updateTitle(&window);
        }
        g_lastMouseX = x;
        g_lastMouseY = y;
    };

    window.onMouseWheel = [&](int delta) {
        if (delta > 0) {
            g_viewTransform.addDistanceD(0.4f);
            g_zoomScale *= 1.08f;
        } else {
            g_viewTransform.addDistanceD(-0.4f);
            g_zoomScale /= 1.08f;
        }
        updateTitle(&window);
    };

    updateTitle(&window);
    window.run();

    return 0;
}
