#ifndef LAB6_HIDDENSURFACE_H
#define LAB6_HIDDENSURFACE_H

#include <vector>
#include <string>

namespace Lab6 {

struct Vec3 {
    float x, y, z;
    Vec3(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f) : x(_x), y(_y), z(_z) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
};

struct ColorRGB {
    unsigned char r, g, b;
    ColorRGB(unsigned char _r = 0, unsigned char _g = 0, unsigned char _b = 0)
        : r(_r), g(_g), b(_b) {}
};

// Một mặt đa giác 3D (các đỉnh sắp xếp ngược chiều kim đồng hồ khi nhìn từ ngoài)
struct Face {
    std::vector<int> indices;
    ColorRGB color;
};

struct Scene3D {
    std::string name;
    std::vector<Vec3> vertices;
    std::vector<Face> faces;
};

struct Camera {
    float rotX = 25.0f;
    float rotY = -35.0f;
    float distance = 5.5f;
    float fovScale = 600.0f;
};

// Vùng đệm khung (Fresh) & vùng đệm chiều sâu (Depth) theo Slide CG.6
class Framebuffer {
public:
    int width;
    int height;
    std::vector<unsigned char> colorBuf; // Fresh(x, y): RGB
    std::vector<float> depthBuf;         // Depth(x, y): Z-buffer

    Framebuffer(int w = 950, int h = 680);
    void resize(int w, int h);
    void clear(ColorRGB bg);
    void setPixel(int x, int y, ColorRGB c);
    void drawLine2D(int x0, int y0, int x1, int y1, ColorRGB c);
    void drawLineDepth(int x0, int y0, float z0, int x1, int y1, float z1, ColorRGB c);
    void renderGL() const;
};

// Tạo các mô hình 3D chuẩn để minh hoạ từng thuật toán
Scene3D createCubeScene();          // Khối lập phương (lồi, minh hoạ 6.1 Back-face)
Scene3D createIntersectingScene();  // Lập phương giao hình chóp (minh hoạ 6.2 Deep-buffer)
Scene3D createMultiObjectScene();   // Nhiều khối tách rời theo chiều sâu (minh hoạ 6.3 Deep-sorting)

// 6.1. Thuật toán Back-face (Slide 11, 12)
void renderBackFace(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                    bool showEdges, int& outVisibleFaces, int& outTotalFaces);

// 6.2. Thuật toán Deep-buffer / Z-buffer (Slide 17 - 20)
void renderDeepBuffer(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                      bool showEdges);

// 6.3. Thuật toán Deep-sorting / Painter's Algorithm (Slide 14 - 16)
void renderDeepSorting(Framebuffer& fb, const Scene3D& scene, const Camera& cam,
                       bool showEdges);

} // namespace Lab6

#endif // LAB6_HIDDENSURFACE_H
