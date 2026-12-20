#include "HiddenSurface.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>
#include <algorithm>
#include <limits>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Lab6 {

namespace {

inline float degToRad(float deg) {
    return deg * static_cast<float>(M_PI) / 180.0f;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Xoay điểm theo góc nhìn camera (hệ tọa độ tay phải: X phải, Y lên, Z hướng về mắt)
Vec3 rotateToCameraSpace(const Vec3& p, const Camera& cam) {
    float ry = degToRad(cam.rotY);
    float rx = degToRad(cam.rotX);

    // Quay quanh trục Y
    float cosY = std::cos(ry), sinY = std::sin(ry);
    float x1 = p.x * cosY + p.z * sinY;
    float y1 = p.y;
    float z1 = -p.x * sinY + p.z * cosY;

    // Quay quanh trục X
    float cosX = std::cos(rx), sinX = std::sin(rx);
    float x2 = x1;
    float y2 = y1 * cosX - z1 * sinX;
    float z2 = y1 * sinX + z1 * cosX;

    return Vec3(x2, y2, z2);
}

struct ScreenVertex {
    float x, y; // Tọa độ màn hình (pixel)
    float z;    // Độ sâu tuyến tính trên mặt phẳng chiếu: z = 1 - near / z_cam (tăng theo khoảng cách tới camera)
    bool valid;
};

// Chiếu phối cảnh từ không gian xoay sang tọa độ màn hình + độ sâu tuyến tính
ScreenVertex projectPoint(const Vec3& pRot, const Camera& cam, int w, int h) {
    ScreenVertex sv;
    float zCam = cam.distance - pRot.z; // Camera đặt tại (0, 0, cam.distance) nhìn về gốc O
    const float nearPlane = 0.2f;
    if (zCam <= nearPlane) {
        sv.valid = false;
        sv.x = sv.y = sv.z = 0.0f;
        return sv;
    }
    sv.valid = true;
    sv.x = w * 0.5f + (pRot.x / zCam) * cam.fovScale;
    sv.y = h * 0.5f + (pRot.y / zCam) * cam.fovScale;
    // 1 - near/zCam tăng đơn điệu theo zCam và là hàm tuyến tính trên mặt phẳng ảnh (x, y)
    sv.z = 1.0f - (nearPlane / zCam);
    return sv;
}

// Quét tam giác theo dòng quét: dùng cho cả Deep-buffer (Z-buffer) và Painter/Back-face
void rasterizeTriangle(Framebuffer& fb, const ScreenVertex& p0, const ScreenVertex& p1,
                       const ScreenVertex& p2, ColorRGB color, bool useZBuffer) {
    // Phương trình mặt phẳng theo Slide 20: A*x + B*y + C*z + D = 0
    Vec3 e1(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
    Vec3 e2(p2.x - p0.x, p2.y - p0.y, p2.z - p0.z);
    Vec3 n = cross(e1, e2);
    float A = n.x, B = n.y, C = n.z;
    if (std::abs(C) < 1e-8f) return; // Tam giác suy biến (vuông góc mặt chiếu)
    float D = -(A * p0.x + B * p0.y + C * p0.z);

    // Sắp xếp 3 đỉnh theo y tăng dần
    ScreenVertex v0 = p0, v1 = p1, v2 = p2;
    if (v0.y > v1.y) std::swap(v0, v1);
    if (v0.y > v2.y) std::swap(v0, v2);
    if (v1.y > v2.y) std::swap(v1, v2);

    int yStart = std::max(0, static_cast<int>(std::ceil(v0.y - 0.5f)));
    int yEnd   = std::min(fb.height - 1, static_cast<int>(std::floor(v2.y - 0.5f)));

    auto interpX = [](const ScreenVertex& a, const ScreenVertex& b, float y) -> float {
        float dy = b.y - a.y;
        if (std::abs(dy) < 1e-6f) return a.x;
        return a.x + (y - a.y) * (b.x - a.x) / dy;
    };

    float dz = -A / C; // Slide 20: z_{i+1} = z_i - A/C khi x tăng thêm 1

    for (int y = yStart; y <= yEnd; ++y) {
        float yf = y + 0.5f;
        float xL = interpX(v0, v2, yf);
        float xR = (yf < v1.y) ? interpX(v0, v1, yf) : interpX(v1, v2, yf);
        if (xL > xR) std::swap(xL, xR);

        int xStart = std::max(0, static_cast<int>(std::ceil(xL - 0.5f)));
        int xEnd   = std::min(fb.width - 1, static_cast<int>(std::floor(xR - 0.5f)));
        if (xStart > xEnd) continue;

        // Độ sâu z tại điểm đầu dòng quét: z = -(A*x + B*y + D) / C
        float z = -(A * (xStart + 0.5f) + B * yf + D) / C;
        int rowOffset = y * fb.width;

        for (int x = xStart; x <= xEnd; ++x) {
            if (useZBuffer) {
                int idx = rowOffset + x;
                if (z < fb.depthBuf[idx]) {
                    fb.depthBuf[idx] = z;
                    fb.setPixel(x, y, color);
                }
            } else {
                fb.setPixel(x, y, color);
            }
            z += dz;
        }
    }
}

void drawFaceEdges(Framebuffer& fb, const std::vector<ScreenVertex>& sv,
                   const Face& face, bool useZBuffer, ColorRGB edgeColor) {
    int n = static_cast<int>(face.indices.size());
    for (int i = 0; i < n; ++i) {
        const ScreenVertex& a = sv[face.indices[i]];
        const ScreenVertex& b = sv[face.indices[(i + 1) % n]];
        if (!a.valid || !b.valid) continue;
        int x0 = static_cast<int>(std::round(a.x));
        int y0 = static_cast<int>(std::round(a.y));
        int x1 = static_cast<int>(std::round(b.x));
        int y1 = static_cast<int>(std::round(b.y));
        if (useZBuffer) {
            fb.drawLineDepth(x0, y0, a.z, x1, y1, b.z, edgeColor);
        } else {
            fb.drawLine2D(x0, y0, x1, y1, edgeColor);
        }
    }
}

void appendBox(Scene3D& scene, Vec3 center, Vec3 half, const ColorRGB colors[6]) {
    int base = static_cast<int>(scene.vertices.size());
    float cx = center.x, cy = center.y, cz = center.z;
    float hx = half.x, hy = half.y, hz = half.z;

    scene.vertices.push_back(Vec3(cx - hx, cy - hy, cz + hz)); // 0
    scene.vertices.push_back(Vec3(cx + hx, cy - hy, cz + hz)); // 1
    scene.vertices.push_back(Vec3(cx + hx, cy + hy, cz + hz)); // 2
    scene.vertices.push_back(Vec3(cx - hx, cy + hy, cz + hz)); // 3
    scene.vertices.push_back(Vec3(cx - hx, cy - hy, cz - hz)); // 4
    scene.vertices.push_back(Vec3(cx + hx, cy - hy, cz - hz)); // 5
    scene.vertices.push_back(Vec3(cx + hx, cy + hy, cz - hz)); // 6
    scene.vertices.push_back(Vec3(cx - hx, cy + hy, cz - hz)); // 7

    // Thứ tự đỉnh ngược chiều kim đồng hồ khi nhìn từ ngoài (quy tắc bàn tay phải)
    scene.faces.push_back({ {base + 0, base + 1, base + 2, base + 3}, colors[0] }); // Trước (+Z)
    scene.faces.push_back({ {base + 5, base + 4, base + 7, base + 6}, colors[1] }); // Sau (-Z)
    scene.faces.push_back({ {base + 1, base + 5, base + 6, base + 2}, colors[2] }); // Phải (+X)
    scene.faces.push_back({ {base + 4, base + 0, base + 3, base + 7}, colors[3] }); // Trái (-X)
    scene.faces.push_back({ {base + 3, base + 2, base + 6, base + 7}, colors[4] }); // Trên (+Y)
    scene.faces.push_back({ {base + 4, base + 5, base + 1, base + 0}, colors[5] }); // Dưới (-Y)
}

void appendPyramid(Scene3D& scene, Vec3 baseCenter, float halfW, float height, const ColorRGB colors[5]) {
    int base = static_cast<int>(scene.vertices.size());
    float x = baseCenter.x, y = baseCenter.y, z = baseCenter.z;

    scene.vertices.push_back(Vec3(x - halfW, y, z + halfW)); // 0: trước trái
    scene.vertices.push_back(Vec3(x + halfW, y, z + halfW)); // 1: trước phải
    scene.vertices.push_back(Vec3(x + halfW, y, z - halfW)); // 2: sau phải
    scene.vertices.push_back(Vec3(x - halfW, y, z - halfW)); // 3: sau trái
    scene.vertices.push_back(Vec3(x, y + height, z));        // 4: đỉnh chóp

    scene.faces.push_back({ {base + 0, base + 3, base + 2, base + 1}, colors[0] }); // Đáy (-Y)
    scene.faces.push_back({ {base + 0, base + 1, base + 4}, colors[1] });           // Mặt trước
    scene.faces.push_back({ {base + 1, base + 2, base + 4}, colors[2] });           // Mặt phải
    scene.faces.push_back({ {base + 2, base + 3, base + 4}, colors[3] });           // Mặt sau
    scene.faces.push_back({ {base + 3, base + 0, base + 4}, colors[4] });           // Mặt trái
}

void appendTriangularPrism(Scene3D& scene, Vec3 center, float radius, float height, const ColorRGB colors[5]) {
    int base = static_cast<int>(scene.vertices.size());
    float yBot = center.y - height * 0.5f;
    float yTop = center.y + height * 0.5f;

    float angles[3] = {
        static_cast<float>(M_PI * 0.5),
        static_cast<float>(M_PI * 0.5 + 2.0 * M_PI / 3.0),
        static_cast<float>(M_PI * 0.5 + 4.0 * M_PI / 3.0)
    };
    for (int i = 0; i < 3; ++i) {
        float px = center.x + radius * std::cos(angles[i]);
        float pz = center.z - radius * std::sin(angles[i]);
        scene.vertices.push_back(Vec3(px, yBot, pz)); // 0, 1, 2: đáy
    }
    for (int i = 0; i < 3; ++i) {
        float px = center.x + radius * std::cos(angles[i]);
        float pz = center.z - radius * std::sin(angles[i]);
        scene.vertices.push_back(Vec3(px, yTop, pz)); // 3, 4, 5: nắp
    }

    scene.faces.push_back({ {base + 0, base + 2, base + 1}, colors[0] });           // Đáy dưới (-Y)
    scene.faces.push_back({ {base + 3, base + 4, base + 5}, colors[1] });           // Nắp trên (+Y)
    scene.faces.push_back({ {base + 0, base + 1, base + 4, base + 3}, colors[2] }); // Mặt bên 1
    scene.faces.push_back({ {base + 1, base + 2, base + 5, base + 4}, colors[3] }); // Mặt bên 2
    scene.faces.push_back({ {base + 2, base + 0, base + 3, base + 5}, colors[4] }); // Mặt bên 3
}

} // namespace

// =========================================================================
// FRAMEBUFFER (VÙNG ĐỆM KHUNG & VÙNG ĐỆM CHIỀU SÂU)
// =========================================================================
Framebuffer::Framebuffer(int w, int h) : width(w), height(h) {
    resize(w, h);
}

void Framebuffer::resize(int w, int h) {
    width = std::max(1, w);
    height = std::max(1, h);
    colorBuf.assign(width * height * 3, 0);
    depthBuf.assign(width * height, std::numeric_limits<float>::max());
}

void Framebuffer::clear(ColorRGB bg) {
    // Khởi tạo Depth(x, y) = max và Fresh(x, y) = Background (Slide 19)
    int total = width * height;
    for (int i = 0; i < total; ++i) {
        colorBuf[i * 3 + 0] = bg.r;
        colorBuf[i * 3 + 1] = bg.g;
        colorBuf[i * 3 + 2] = bg.b;
        depthBuf[i] = std::numeric_limits<float>::max();
    }
}

void Framebuffer::setPixel(int x, int y, ColorRGB c) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    int idx = (y * width + x) * 3;
    colorBuf[idx + 0] = c.r;
    colorBuf[idx + 1] = c.g;
    colorBuf[idx + 2] = c.b;
}

void Framebuffer::drawLine2D(int x0, int y0, int x1, int y1, ColorRGB c) {
    int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    while (true) {
        setPixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void Framebuffer::drawLineDepth(int x0, int y0, float z0, int x1, int y1, float z1, ColorRGB c) {
    int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    int steps = std::max(dx, dy);
    if (steps == 0) {
        if (x0 >= 0 && x0 < width && y0 >= 0 && y0 < height) {
            int idx = y0 * width + x0;
            if (z0 - 2e-4f <= depthBuf[idx]) setPixel(x0, y0, c);
        }
        return;
    }
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / steps;
        float z = z0 + (z1 - z0) * t;
        if (x0 >= 0 && x0 < width && y0 >= 0 && y0 < height) {
            int idx = y0 * width + x0;
            if (z - 2e-4f <= depthBuf[idx]) {
                setPixel(x0, y0, c);
            }
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void Framebuffer::renderGL() const {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glRasterPos2i(0, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, colorBuf.data());
}

// =========================================================================
// CÁC MÔ HÌNH 3D MẪU
// =========================================================================
Scene3D createCubeScene() {
    Scene3D s;
    s.name = "Khoi Lap Phuong (Cube)";
    ColorRGB cols[6] = {
        ColorRGB(66, 165, 245),  // Trước: Xanh dương
        ColorRGB(239, 83, 80),   // Sau: Đỏ
        ColorRGB(102, 187, 106), // Phải: Xanh lá
        ColorRGB(255, 167, 38),  // Trái: Cam
        ColorRGB(255, 238, 88),  // Trên: Vàng
        ColorRGB(171, 71, 188)   // Dưới: Tím
    };
    appendBox(s, Vec3(0.0f, 0.0f, 0.0f), Vec3(1.05f, 1.05f, 1.05f), cols);
    return s;
}

Scene3D createIntersectingScene() {
    Scene3D s;
    s.name = "Lap Phuong Giao Hinh Chop";
    ColorRGB boxCols[6] = {
        ColorRGB(52, 152, 219),
        ColorRGB(41, 128, 185),
        ColorRGB(72, 201, 176),
        ColorRGB(26, 188, 156),
        ColorRGB(93, 173, 226),
        ColorRGB(46, 134, 193)
    };
    ColorRGB pyrCols[5] = {
        ColorRGB(192, 57, 43),
        ColorRGB(243, 156, 18),
        ColorRGB(231, 76, 60),
        ColorRGB(230, 126, 34),
        ColorRGB(241, 196, 15)
    };
    appendBox(s, Vec3(-0.30f, -0.15f, 0.0f), Vec3(0.95f, 0.72f, 0.95f), boxCols);
    appendPyramid(s, Vec3(0.28f, -1.00f, 0.12f), 1.02f, 2.25f, pyrCols);
    return s;
}

Scene3D createMultiObjectScene() {
    Scene3D s;
    s.name = "Nhieu Khoi Tach Roi (Cube + Chop + Lang Tru)";
    ColorRGB boxCols[6] = {
        ColorRGB(66, 165, 245),
        ColorRGB(30, 136, 229),
        ColorRGB(100, 181, 246),
        ColorRGB(25, 118, 210),
        ColorRGB(144, 202, 249),
        ColorRGB(21, 101, 192)
    };
    ColorRGB pyrCols[5] = {
        ColorRGB(211, 47, 47),
        ColorRGB(255, 167, 38),
        ColorRGB(239, 83, 80),
        ColorRGB(251, 140, 0),
        ColorRGB(255, 202, 40)
    };
    ColorRGB prismCols[5] = {
        ColorRGB(46, 125, 50),
        ColorRGB(129, 199, 132),
        ColorRGB(102, 187, 106),
        ColorRGB(67, 160, 71),
        ColorRGB(165, 214, 167)
    };
    appendBox(s, Vec3(-1.35f, 0.0f, 0.35f), Vec3(0.65f, 0.65f, 0.65f), boxCols);
    appendPyramid(s, Vec3(0.0f, -0.68f, -1.25f), 0.78f, 1.48f, pyrCols);
    appendTriangularPrism(s, Vec3(1.35f, 0.0f, 0.35f), 0.75f, 1.30f, prismCols);
    return s;
}

// =========================================================================
// 6.1. THUẬT TOÁN BACK-FACE (SLIDE 11, 12)
// =========================================================================
void renderBackFace(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                    bool showEdges, int& outVisibleFaces, int& outTotalFaces) {
    fb.clear(ColorRGB(24, 28, 36));

    int nV = static_cast<int>(scene.vertices.size());
    std::vector<Vec3> rotPts(nV);
    std::vector<ScreenVertex> screenPts(nV);
    for (int i = 0; i < nV; ++i) {
        rotPts[i] = rotateToCameraSpace(scene.vertices[i], cam);
        screenPts[i] = projectPoint(rotPts[i], cam, fb.width, fb.height);
    }

    Vec3 eyePos(0.0f, 0.0f, cam.distance); // Vị trí mắt quan sát
    outTotalFaces = static_cast<int>(scene.faces.size());
    outVisibleFaces = 0;

    for (const Face& f : scene.faces) {
        if (f.indices.size() < 3) continue;
        const Vec3& p0 = rotPts[f.indices[0]];
        const Vec3& p1 = rotPts[f.indices[1]];
        const Vec3& p2 = rotPts[f.indices[2]];

        // Slide 11: Véctơ pháp tuyến N = (P1 - P0) x (P2 - P0) (quy tắc bàn tay phải)
        Vec3 N = cross(p1 - p0, p2 - p0);
        // Slide 12: Véctơ hướng nhìn V hướng từ mặt về mắt quan sát
        Vec3 V = eyePos - p0;

        // Slide 12: Nếu V . N >= 0 (cos(theta) >= 0) thì mặt phẳng nhìn thấy
        if (dot(V, N) <= 0.0f) continue;

        outVisibleFaces++;

        for (size_t k = 1; k + 1 < f.indices.size(); ++k) {
            const ScreenVertex& s0 = screenPts[f.indices[0]];
            const ScreenVertex& s1 = screenPts[f.indices[k]];
            const ScreenVertex& s2 = screenPts[f.indices[k + 1]];
            if (s0.valid && s1.valid && s2.valid) {
                rasterizeTriangle(fb, s0, s1, s2, f.color, false);
            }
        }
        if (showEdges) {
            drawFaceEdges(fb, screenPts, f, false, ColorRGB(20, 22, 28));
        }
    }
}

// =========================================================================
// 6.2. THUẬT TOÁN DEEP-BUFFER / Z-BUFFER (SLIDE 17 - 20)
// =========================================================================
void renderDeepBuffer(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                      bool showEdges) {
    fb.clear(ColorRGB(24, 28, 36));

    int nV = static_cast<int>(scene.vertices.size());
    std::vector<ScreenVertex> screenPts(nV);
    for (int i = 0; i < nV; ++i) {
        Vec3 rot = rotateToCameraSpace(scene.vertices[i], cam);
        screenPts[i] = projectPoint(rot, cam, fb.width, fb.height);
    }

    // Duyệt qua từng mặt và so sánh độ sâu Z từng pixel với Depth(x, y)
    for (const Face& f : scene.faces) {
        if (f.indices.size() < 3) continue;
        for (size_t k = 1; k + 1 < f.indices.size(); ++k) {
            const ScreenVertex& s0 = screenPts[f.indices[0]];
            const ScreenVertex& s1 = screenPts[f.indices[k]];
            const ScreenVertex& s2 = screenPts[f.indices[k + 1]];
            if (s0.valid && s1.valid && s2.valid) {
                rasterizeTriangle(fb, s0, s1, s2, f.color, true);
            }
        }
        if (showEdges) {
            drawFaceEdges(fb, screenPts, f, true, ColorRGB(20, 22, 28));
        }
    }
}

// =========================================================================
// 6.3. THUẬT TOÁN DEEP-SORTING / PAINTER'S ALGORITHM (SLIDE 14 - 16)
// =========================================================================
void renderDeepSorting(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                       bool showEdges) {
    fb.clear(ColorRGB(24, 28, 36));

    int nV = static_cast<int>(scene.vertices.size());
    std::vector<Vec3> rotPts(nV);
    std::vector<ScreenVertex> screenPts(nV);
    for (int i = 0; i < nV; ++i) {
        rotPts[i] = rotateToCameraSpace(scene.vertices[i], cam);
        screenPts[i] = projectPoint(rotPts[i], cam, fb.width, fb.height);
    }

    struct FaceDepth {
        int faceIndex;
        float avgZ;
    };
    std::vector<FaceDepth> sortedFaces;
    sortedFaces.reserve(scene.faces.size());

    // Slide 15, 16: Tính độ sâu Z trung bình của từng đa giác (Z tăng theo khoảng cách tới camera)
    for (int i = 0; i < static_cast<int>(scene.faces.size()); ++i) {
        const Face& f = scene.faces[i];
        if (f.indices.size() < 3) continue;
        float sumZ = 0.0f;
        for (int vi : f.indices) {
            sumZ += (cam.distance - rotPts[vi].z);
        }
        sortedFaces.push_back({ i, sumZ / static_cast<float>(f.indices.size()) });
    }

    // Slide 15: Sắp xếp các đa giác theo chiều sâu z giảm dần (xa nhất vẽ trước, gần nhất vẽ sau)
    std::sort(sortedFaces.begin(), sortedFaces.end(), [](const FaceDepth& a, const FaceDepth& b) {
        return a.avgZ > b.avgZ;
    });

    for (const FaceDepth& item : sortedFaces) {
        const Face& f = scene.faces[item.faceIndex];
        for (size_t k = 1; k + 1 < f.indices.size(); ++k) {
            const ScreenVertex& s0 = screenPts[f.indices[0]];
            const ScreenVertex& s1 = screenPts[f.indices[k]];
            const ScreenVertex& s2 = screenPts[f.indices[k + 1]];
            if (s0.valid && s1.valid && s2.valid) {
                rasterizeTriangle(fb, s0, s1, s2, f.color, false);
            }
        }
        if (showEdges) {
            drawFaceEdges(fb, screenPts, f, false, ColorRGB(20, 22, 28));
        }
    }
}

} // namespace Lab6
