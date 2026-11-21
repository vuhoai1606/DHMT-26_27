#include "Model3D.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <set>
#include <utility>

namespace Lab4 {

// Bảng màu phân biệt cho các mặt đa giác
static const Point3D PALETTE[] = {
    Point3D(0.35f, 0.65f, 0.95f), // Xanh dương
    Point3D(0.95f, 0.45f, 0.35f), // Đỏ cam
    Point3D(0.35f, 0.85f, 0.55f), // Xanh lá
    Point3D(0.95f, 0.80f, 0.30f), // Vàng ấm
    Point3D(0.75f, 0.50f, 0.90f), // Tím
    Point3D(0.30f, 0.85f, 0.85f), // Cyan
    Point3D(0.95f, 0.50f, 0.70f)  // Hồng
};
static const int PALETTE_SIZE = sizeof(PALETTE) / sizeof(PALETTE[0]);

Point3D Model3D::getCentroid() const {
    if (wireframe.numVertex == 0) return Point3D(0, 0, 0);
    float minX = 1e9f, maxX = -1e9f;
    float minY = 1e9f, maxY = -1e9f;
    float minZ = 1e9f, maxZ = -1e9f;

    for (int i = 1; i <= wireframe.numVertex; ++i) {
        const Point3D& p = wireframe.vertex[i];
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        minZ = std::min(minZ, p.z); maxZ = std::max(maxZ, p.z);
    }
    return Point3D((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f);
}

float Model3D::getBoundingRadius() const {
    Point3D c = getCentroid();
    float maxDist = 0.5f;
    for (int i = 1; i <= wireframe.numVertex; ++i) {
        float dx = wireframe.vertex[i].x - c.x;
        float dy = wireframe.vertex[i].y - c.y;
        float dz = wireframe.vertex[i].z - c.z;
        float d = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d > maxDist) maxDist = d;
    }
    return maxDist;
}

void Model3D::autoCenter() {
    Point3D c = getCentroid();
    for (int i = 1; i <= wireframe.numVertex; ++i) {
        wireframe.vertex[i].x -= c.x;
        wireframe.vertex[i].y -= c.y;
        wireframe.vertex[i].z -= c.z;
    }
    for (int i = 1; i <= faceModel.numVertex; ++i) {
        faceModel.vertex[i].x -= c.x;
        faceModel.vertex[i].y -= c.y;
        faceModel.vertex[i].z -= c.z;
    }
    radius = getBoundingRadius();
}

// =========================================================================
// 1. NGÔI NHÀ SLIDE 21 (House - 10 đỉnh, 17 cạnh, 7 mặt)
// =========================================================================
Model3D createHouseSlide21() {
    Model3D m;
    m.name = "Ngoi Nha 3D (House - Slide 21)";

    // 10 đỉnh từ Slide 21
    std::vector<Point3D> rawV = {
        Point3D(0.0f, 0.0f, 0.0f),       // Đỉnh 1
        Point3D(0.0f, 1.0f, 0.0f),       // Đỉnh 2
        Point3D(0.0f, 1.0f, 1.0f),       // Đỉnh 3
        Point3D(0.0f, 0.5f, 1.5f),       // Đỉnh 4 (Chóp mái trước)
        Point3D(0.0f, 0.0f, 1.0f),       // Đỉnh 5
        Point3D(1.0f, 0.0f, 0.0f),       // Đỉnh 6
        Point3D(1.0f, 1.0f, 0.0f),       // Đỉnh 7
        Point3D(1.0f, 1.0f, 1.0f),       // Đỉnh 8
        Point3D(1.0f, 0.5f, 1.5f),       // Đỉnh 9 (Chóp mái sau)
        Point3D(1.0f, 0.0f, 1.0f)        // Đỉnh 10
    };

    m.wireframe.numVertex = 10;
    m.wireframe.vertex.resize(11);
    for (int i = 0; i < 10; ++i) m.wireframe.vertex[i + 1] = rawV[i];

    // 17 cạnh từ Slide 21
    m.wireframe.edge = {
        EdgeType(1, 2), EdgeType(2, 3), EdgeType(3, 4), EdgeType(4, 5), EdgeType(5, 1),
        EdgeType(6, 7), EdgeType(7, 8), EdgeType(8, 9), EdgeType(9, 10), EdgeType(10, 6),
        EdgeType(1, 6), EdgeType(2, 7), EdgeType(3, 8), EdgeType(4, 9), EdgeType(5, 10),
        EdgeType(2, 5), EdgeType(1, 3)
    };
    m.wireframe.numEdge = (int)m.wireframe.edge.size();

    // 7 mặt đa giác
    m.faceModel.numVertex = 10;
    m.faceModel.vertex = m.wireframe.vertex;

    auto addFace = [&](const std::vector<int>& idxs, const Point3D& col) {
        FaceType ft;
        ft.nFace = (int)idxs.size();
        ft.indexFace = idxs;
        ft.color = col;
        m.faceModel.face.push_back(ft);
    };

    addFace({ 1, 2, 3, 4, 5 }, PALETTE[0]); // Đầu nhà trước
    addFace({ 6, 10, 9, 8, 7 }, PALETTE[1]); // Đầu nhà sau
    addFace({ 1, 6, 7, 2 }, PALETTE[2]); // Đáy
    addFace({ 2, 7, 8, 3 }, PALETTE[3]); // Tường phải
    addFace({ 3, 8, 9, 4 }, PALETTE[4]); // Mái phải
    addFace({ 4, 9, 10, 5 }, PALETTE[5]); // Mái trái
    addFace({ 5, 10, 6, 1 }, PALETTE[6]); // Tường trái

    m.faceModel.numFace = (int)m.faceModel.face.size();
    m.autoCenter();
    return m;
}

// =========================================================================
// 2. LĂNG TRỤ TAM GIÁC SLIDE 25 (Prism - 6 đỉnh, 9 cạnh, 5 mặt)
// =========================================================================
Model3D createPrismSlide25() {
    Model3D m;
    m.name = "Lang Tru Tam Giac (Prism - Slide 25)";

    std::vector<Point3D> rawV = {
        Point3D(0.0f, 0.0f, 1.0f), // 1
        Point3D(1.0f, 0.0f, 0.0f), // 2
        Point3D(0.0f, 0.0f, 0.0f), // 3
        Point3D(0.0f, 1.5f, 1.0f), // 4
        Point3D(1.0f, 1.5f, 0.0f), // 5
        Point3D(0.0f, 1.5f, 0.0f)  // 6
    };

    m.wireframe.numVertex = 6;
    m.wireframe.vertex.resize(7);
    for (int i = 0; i < 6; ++i) m.wireframe.vertex[i + 1] = rawV[i];

    m.wireframe.edge = {
        EdgeType(1, 3), EdgeType(3, 2), EdgeType(2, 1),
        EdgeType(4, 6), EdgeType(6, 5), EdgeType(5, 4),
        EdgeType(1, 4), EdgeType(2, 5), EdgeType(3, 6)
    };
    m.wireframe.numEdge = (int)m.wireframe.edge.size();

    m.faceModel.numVertex = 6;
    m.faceModel.vertex = m.wireframe.vertex;

    auto addFace = [&](const std::vector<int>& idxs, const Point3D& col) {
        FaceType ft;
        ft.nFace = (int)idxs.size();
        ft.indexFace = idxs;
        ft.color = col;
        m.faceModel.face.push_back(ft);
    };

    addFace({ 1, 3, 2 }, PALETTE[0]);
    addFace({ 4, 5, 6 }, PALETTE[1]);
    addFace({ 1, 4, 6, 3 }, PALETTE[2]);
    addFace({ 3, 6, 5, 2 }, PALETTE[3]);
    addFace({ 1, 2, 5, 4 }, PALETTE[4]);

    m.faceModel.numFace = (int)m.faceModel.face.size();
    m.autoCenter();
    return m;
}

// =========================================================================
// 3. KHỐI LẬP PHƯƠNG ĐƠN VỊ SLIDE 17 (Cube - 8 đỉnh, 12 cạnh, 6 mặt)
// =========================================================================
Model3D createCubeSlide17() {
    Model3D m;
    m.name = "Khoi Lap Phuong Don Vi (Cube - Slide 17)";

    std::vector<Point3D> rawV = {
        Point3D(0, 0, 0), Point3D(1, 0, 0), Point3D(1, 1, 0), Point3D(0, 1, 0),
        Point3D(0, 0, 1), Point3D(1, 0, 1), Point3D(1, 1, 1), Point3D(0, 1, 1)
    };

    m.wireframe.numVertex = 8;
    m.wireframe.vertex.resize(9);
    for (int i = 0; i < 8; ++i) m.wireframe.vertex[i + 1] = rawV[i];

    m.wireframe.edge = {
        EdgeType(1, 2), EdgeType(2, 3), EdgeType(3, 4), EdgeType(4, 1),
        EdgeType(5, 6), EdgeType(6, 7), EdgeType(7, 8), EdgeType(8, 5),
        EdgeType(1, 5), EdgeType(2, 6), EdgeType(3, 7), EdgeType(4, 8)
    };
    m.wireframe.numEdge = (int)m.wireframe.edge.size();

    m.faceModel.numVertex = 8;
    m.faceModel.vertex = m.wireframe.vertex;

    auto addFace = [&](const std::vector<int>& idxs, const Point3D& col) {
        FaceType ft;
        ft.nFace = (int)idxs.size();
        ft.indexFace = idxs;
        ft.color = col;
        m.faceModel.face.push_back(ft);
    };

    addFace({ 1, 4, 3, 2 }, PALETTE[0]); // Đáy
    addFace({ 5, 6, 7, 8 }, PALETTE[1]); // Đỉnh
    addFace({ 1, 2, 6, 5 }, PALETTE[2]); // Trước
    addFace({ 2, 3, 7, 6 }, PALETTE[3]); // Phải
    addFace({ 3, 4, 8, 7 }, PALETTE[4]); // Sau
    addFace({ 4, 1, 5, 8 }, PALETTE[5]); // Trái

    m.faceModel.numFace = (int)m.faceModel.face.size();
    m.autoCenter();
    return m;
}

// =========================================================================
// 4. HÌNH CHÓP TỨ GIÁC SLIDE 17 (Pyramid - 5 đỉnh, 8 cạnh, 5 mặt)
// =========================================================================
Model3D createPyramidSlide17() {
    Model3D m;
    m.name = "Hinh Chop Tu Giac (Pyramid - Slide 17)";

    std::vector<Point3D> rawV = {
        Point3D(-1, -1, 0), Point3D(1, -1, 0), Point3D(1, 1, 0), Point3D(-1, 1, 0),
        Point3D(0, 0, 1.6f)
    };

    m.wireframe.numVertex = 5;
    m.wireframe.vertex.resize(6);
    for (int i = 0; i < 5; ++i) m.wireframe.vertex[i + 1] = rawV[i];

    m.wireframe.edge = {
        EdgeType(1, 2), EdgeType(2, 3), EdgeType(3, 4), EdgeType(4, 1),
        EdgeType(1, 5), EdgeType(2, 5), EdgeType(3, 5), EdgeType(4, 5)
    };
    m.wireframe.numEdge = (int)m.wireframe.edge.size();

    m.faceModel.numVertex = 5;
    m.faceModel.vertex = m.wireframe.vertex;

    auto addFace = [&](const std::vector<int>& idxs, const Point3D& col) {
        FaceType ft;
        ft.nFace = (int)idxs.size();
        ft.indexFace = idxs;
        ft.color = col;
        m.faceModel.face.push_back(ft);
    };

    addFace({ 1, 4, 3, 2 }, PALETTE[0]);
    addFace({ 1, 2, 5 },    PALETTE[1]);
    addFace({ 2, 3, 5 },    PALETTE[2]);
    addFace({ 3, 4, 5 },    PALETTE[3]);
    addFace({ 4, 1, 5 },    PALETTE[4]);

    m.faceModel.numFace = (int)m.faceModel.face.size();
    m.autoCenter();
    return m;
}

// =========================================================================
// 5. KHỐI CHỮ L SLIDE 22 (L-Shape - 12 đỉnh, 10 cạnh)
// =========================================================================
Model3D createLShapeSlide22() {
    Model3D m;
    m.name = "Khoi Chu L (L-Shape - Slide 22)";

    std::vector<Point3D> rawV = {
        Point3D( 1.0f,  1.0f, -3.0f), Point3D(-1.0f,  1.0f, -3.0f),
        Point3D(-1.0f, -1.0f, -3.0f), Point3D( 1.0f, -1.0f, -3.0f),
        Point3D( 1.0f,  1.0f,  0.0f), Point3D(-1.0f,  1.0f,  0.0f),
        Point3D(-1.0f, -1.0f,  0.0f), Point3D( 1.0f, -1.0f,  0.0f),
        Point3D( 1.0f, -1.0f,  2.0f), Point3D(-1.0f, -1.0f,  2.0f),
        Point3D( 1.0f, -1.0f,  3.0f), Point3D(-1.0f, -1.0f,  3.0f)
    };

    m.wireframe.numVertex = 12;
    m.wireframe.vertex.resize(13);
    for (int i = 0; i < 12; ++i) m.wireframe.vertex[i + 1] = rawV[i];

    m.wireframe.edge = {
        EdgeType(1, 5), EdgeType(2, 6), EdgeType(3, 12), EdgeType(4, 11),
        EdgeType(5, 6), EdgeType(6, 7), EdgeType(7, 8), EdgeType(8, 5),
        EdgeType(9, 10), EdgeType(11, 12),
        EdgeType(1, 2), EdgeType(2, 3), EdgeType(3, 4), EdgeType(4, 1),
        EdgeType(8, 9), EdgeType(7, 10), EdgeType(9, 11), EdgeType(10, 12)
    };
    m.wireframe.numEdge = (int)m.wireframe.edge.size();

    m.faceModel.numVertex = 12;
    m.faceModel.vertex = m.wireframe.vertex;

    auto addFace = [&](const std::vector<int>& idxs, const Point3D& col) {
        FaceType ft;
        ft.nFace = (int)idxs.size();
        ft.indexFace = idxs;
        ft.color = col;
        m.faceModel.face.push_back(ft);
    };

    addFace({ 1, 2, 3, 4 }, PALETTE[0]);
    addFace({ 5, 6, 7, 8 }, PALETTE[1]);
    addFace({ 1, 5, 8, 4 }, PALETTE[2]);
    addFace({ 2, 6, 7, 3 }, PALETTE[3]);
    addFace({ 8, 9, 10, 7 }, PALETTE[4]);
    addFace({ 9, 11, 12, 10 }, PALETTE[5]);

    m.faceModel.numFace = (int)m.faceModel.face.size();
    m.autoCenter();
    return m;
}

// =========================================================================
// HÀM ĐỌC / GHI FILE MÔ HÌNH 3D (.TXT)
// =========================================================================
bool loadModelFromFile(const std::string& filename, Model3D& outModel) {
    std::ifstream in(filename.c_str());
    if (!in.is_open()) return false;

    Model3D m;
    m.name = filename;
    std::string token;

    while (in >> token) {
        if (token == "NAME") {
            std::getline(in >> std::ws, m.name);
        } else if (token == "VERTICES") {
            int count;
            in >> count;
            m.wireframe.numVertex = count;
            m.wireframe.vertex.resize(count + 1);
            for (int i = 1; i <= count; ++i) {
                int id;
                float x, y, z;
                in >> id >> x >> y >> z;
                if (id >= 1 && id <= count) m.wireframe.vertex[id] = Point3D(x, y, z);
                else m.wireframe.vertex[i] = Point3D(x, y, z);
            }
            m.faceModel.numVertex = count;
            m.faceModel.vertex = m.wireframe.vertex;
        } else if (token == "EDGES") {
            int count;
            in >> count;
            m.wireframe.numEdge = count;
            for (int i = 0; i < count; ++i) {
                int id, b, e;
                in >> id >> b >> e;
                m.wireframe.edge.push_back(EdgeType(b, e));
            }
        } else if (token == "FACES") {
            int count;
            in >> count;
            m.faceModel.numFace = count;
            for (int i = 0; i < count; ++i) {
                int id, n;
                in >> id >> n;
                FaceType ft;
                ft.nFace = n;
                for (int j = 0; j < n; ++j) {
                    int vi;
                    in >> vi;
                    ft.indexFace.push_back(vi);
                }
                ft.color = PALETTE[i % PALETTE_SIZE];
                m.faceModel.face.push_back(ft);
            }
        }
    }

    // Tự sinh cạnh nếu file chỉ định nghĩa mặt
    if (m.wireframe.edge.empty() && !m.faceModel.face.empty()) {
        std::set<std::pair<int, int>> edgeSet;
        for (const auto& f : m.faceModel.face) {
            for (int i = 0; i < f.nFace; ++i) {
                int u = f.indexFace[i];
                int v = f.indexFace[(i + 1) % f.nFace];
                if (u > v) std::swap(u, v);
                if (edgeSet.find({u, v}) == edgeSet.end()) {
                    edgeSet.insert({u, v});
                    m.wireframe.edge.push_back(EdgeType(u, v));
                }
            }
        }
        m.wireframe.numEdge = (int)m.wireframe.edge.size();
    }

    m.autoCenter();
    outModel = m;
    return true;
}

bool saveModelToFile(const std::string& filename, const Model3D& model) {
    std::ofstream out(filename.c_str());
    if (!out.is_open()) return false;

    out << "NAME " << model.name << "\n\n";
    out << "VERTICES " << model.wireframe.numVertex << "\n";
    for (int i = 1; i <= model.wireframe.numVertex; ++i) {
        const Point3D& p = model.wireframe.vertex[i];
        out << i << " " << std::fixed << std::setprecision(4)
            << p.x << " " << p.y << " " << p.z << "\n";
    }
    out << "\nEDGES " << model.wireframe.numEdge << "\n";
    for (int i = 0; i < model.wireframe.numEdge; ++i) {
        out << (i + 1) << " " << model.wireframe.edge[i].beginP << " " << model.wireframe.edge[i].endP << "\n";
    }
    out << "\nFACES " << model.faceModel.numFace << "\n";
    for (int i = 0; i < model.faceModel.numFace; ++i) {
        const FaceType& f = model.faceModel.face[i];
        out << (i + 1) << " " << f.nFace;
        for (int vi : f.indexFace) out << " " << vi;
        out << "\n";
    }
    return true;
}

} // namespace Lab4
