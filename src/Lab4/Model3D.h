#ifndef LAB4_MODEL3D_H
#define LAB4_MODEL3D_H

#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

namespace Lab4 {

// =========================================================================
// 1. CẤU TRÚC ĐIỂM 3D (Slide CG.4 trang 23, 26)
// =========================================================================
struct Point3D {
    float x, y, z;
    Point3D(float _x = 0, float _y = 0, float _z = 0) : x(_x), y(_y), z(_z) {}
};

// =========================================================================
// 2. MÔ HÌNH KHUNG KẾT NỐI (4.1. WireFrame Model - Slide 20, 23)
// =========================================================================
struct EdgeType {
    int beginP; // Chỉ số đỉnh đầu (1-based index)
    int endP;   // Chỉ số đỉnh cuối (1-based index)
    EdgeType(int b = 1, int e = 1) : beginP(b), endP(e) {}
};

struct WireFrame {
    int numVertex;
    int numEdge;
    std::vector<Point3D> vertex; // vertex[1..numVertex]
    std::vector<EdgeType> edge;
    WireFrame() : numVertex(0), numEdge(0) {}
};

// =========================================================================
// 3. MÔ HÌNH MẶT ĐA GIÁC (4.2. Polygon Mesh / Face Model - Slide 24, 26)
// =========================================================================
struct FaceType {
    int nFace;                  // Số đỉnh của mặt đa giác
    std::vector<int> indexFace; // Thứ tự các đỉnh tạo nên mặt (1-based index)
    Point3D color;              // Màu sắc của mặt (R, G, B)
    FaceType() : nFace(0), color(0.8f, 0.8f, 0.8f) {}
};

struct FaceModel {
    int numVertex;
    int numFace;
    std::vector<Point3D> vertex; // vertex[1..numVertex]
    std::vector<FaceType> face;
    FaceModel() : numVertex(0), numFace(0) {}
};

// =========================================================================
// 4. MÔ HÌNH VẬT THỂ 3D ĐẦY ĐỦ (Bao gồm cả Khung kết nối & Mặt đa giác)
// =========================================================================
struct Model3D {
    std::string name;
    WireFrame wireframe;
    FaceModel faceModel;
    float radius; // Bán kính bao quanh để tự động co dãn màn hình

    Model3D() : name(""), radius(1.0f) {}

    // Căn giữa tâm vật thể về gốc (0, 0, 0) để khi xoay sẽ quay quanh tâm
    void autoCenter();
    Point3D getCentroid() const;
    float getBoundingRadius() const;
};

// Các mô hình chuẩn theo giáo trình Slide CG.4
Model3D createHouseSlide21();     // Slide 21: Ngôi nhà 10 đỉnh, 17 cạnh, 7 mặt
Model3D createPrismSlide25();     // Slide 25: Lăng trụ tam giác 6 đỉnh, 9 cạnh, 5 mặt
Model3D createCubeSlide17();      // Slide 17: Khối lập phương 8 đỉnh, 12 cạnh, 6 mặt
Model3D createPyramidSlide17();   // Slide 17: Khối chóp 5 đỉnh, 8 cạnh, 5 mặt
Model3D createLShapeSlide22();    // Slide 22: Khối chữ L 12 đỉnh, 10 cạnh

// Đọc và ghi file mô hình 3D (.txt)
bool loadModelFromFile(const std::string& filename, Model3D& outModel);
bool saveModelToFile(const std::string& filename, const Model3D& model);

} // namespace Lab4

#endif // LAB4_MODEL3D_H
