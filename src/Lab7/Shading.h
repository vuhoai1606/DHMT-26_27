#ifndef LAB7_SHADING_H
#define LAB7_SHADING_H

#include <vector>
#include <string>

namespace Lab7 {

struct Vec3 {
    float x, y, z;
    Vec3(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f) : x(_x), y(_y), z(_z) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
};

struct ColorF {
    float r, g, b;
    ColorF(float _r = 0.0f, float _g = 0.0f, float _b = 0.0f) : r(_r), g(_g), b(_b) {}
};

struct Triangle {
    int i0, i1, i2;
};

struct Mesh {
    std::string name;
    std::vector<Vec3> vertices;
    std::vector<Vec3> vertexNormals; // Pháp tuyến đỉnh = trung bình cộng pháp tuyến các mặt chung đỉnh
    std::vector<Triangle> triangles;
    std::vector<Vec3> faceNormals;   // Pháp tuyến đơn vị từng mặt tam giác
    ColorF baseColor;
};

struct Light {
    Vec3 pos = Vec3(1.45f, 1.05f, 2.2f); // Vị trí nguồn sáng trong không gian quan sát
    float Ia = 0.32f;                    // Cường độ ánh sáng môi trường
    float Is = 1.00f;                    // Cường độ nguồn sáng điểm
    float ka = 0.45f;                    // Hệ số phản xạ môi trường
    float kd = 0.85f;                    // Hệ số phản xạ khuếch tán Lambert
    float ks = 0.55f;                    // Hệ số phản xạ gương (specular)
    float shininess = 32.0f;             // Bậc bóng
};

struct Camera {
    float rotX = 20.0f;
    float rotY = -30.0f;
    float distance = 5.2f;
    float fovScale = 640.0f;
};

class Framebuffer {
public:
    int width;
    int height;
    std::vector<unsigned char> colorBuf;
    std::vector<float> depthBuf;

    Framebuffer(int w = 950, int h = 680);
    void resize(int w, int h);
    void clear(unsigned char r, unsigned char g, unsigned char b);
    void setPixel(int x, int y, float r, float g, float b);
    void renderGL() const;
};

// Tính pháp tuyến mặt và pháp tuyến trung bình tại đỉnh (Slide 28, 29)
void computeNormals(Mesh& mesh);

// Các vật thể mặt cong lưới đa giác
Mesh createSphereMesh(float radius = 1.50f, int stacks = 14, int slices = 22);
Mesh createToroidMesh(float R = 1.25f, float a = 0.52f, int nu = 28, int nv = 16);
Mesh createCylinderMesh(float radius = 1.10f, float height = 2.10f, int slices = 24);
Mesh createConeMesh(float radius = 1.25f, float height = 2.20f, int slices = 24);

// 7.1. Tô bóng hằng Lambert (Slide 24 - 27)
void renderLambert(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light);

// 7.2. Tô bóng nội suy Gouraud (Slide 28 - 31)
void renderGouraud(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light);

// 7.3. Tô bóng nội suy Phong (Slide 32 - 33)
void renderPhong(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light);

} // namespace Lab7

#endif // LAB7_SHADING_H
