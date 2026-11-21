#ifndef LAB4_VIEWINGTRANSFORM_H
#define LAB4_VIEWINGTRANSFORM_H

#include "Model3D.h"
#include <iostream>
#include <string>

namespace Lab4 {

// =========================================================================
// LOẠI PHÉP CHIẾU (Slide 29, 46, 48)
// =========================================================================
enum class ProjectionType {
    PERSPECTIVE = 0, // Phép chiếu phối cảnh (Slide 46)
    PARALLEL    = 1  // Phép chiếu song song (Slide 48)
};

// =========================================================================
// MA TRẬN 4x4 BIẾN ĐỔI HỆ TOẠ ĐỘ THUẦN NHẤT 3D (Row-vector convention)
// =========================================================================
struct Matrix4x4 {
    float m[4][4];

    Matrix4x4();
    static Matrix4x4 identity();
    Matrix4x4 operator*(const Matrix4x4& other) const;
    Point3D transformPoint(const Point3D& p) const;
    void print(std::ostream& os, const std::string& name = "") const;
};

// =========================================================================
// LỚP QUẢN LÝ BIẾN ĐỔI HỆ QUAN SÁT THEO SLIDE CG.4 (TRANG 38 - 49)
// =========================================================================
class ViewingTransform {
public:
    ViewingTransform();

    void setAngles(float thetaDeg, float phiDeg);
    void addAngles(float deltaThetaDeg, float deltaPhiDeg);

    void setDistanceR(float r);
    void addDistanceR(float deltaR);

    void setDistanceD(float d);
    void addDistanceD(float deltaD);

    void setProjectionType(ProjectionType type) { m_projType = type; }
    void toggleProjectionType();

    float getThetaDeg() const { return m_thetaDeg; }
    float getPhiDeg() const { return m_phiDeg; }
    float getThetaRad() const { return m_thetaDeg * 3.14159265f / 180.0f; }
    float getPhiRad() const { return m_phiDeg * 3.14159265f / 180.0f; }

    float getR() const { return m_R; }
    float getD() const { return m_D; }
    ProjectionType getProjectionType() const { return m_projType; }
    const char* getProjectionName() const {
        return (m_projType == ProjectionType::PERSPECTIVE) ? "Phoi Canh (Perspective)" : "Song Song (Parallel)";
    }

    // Tọa độ mắt O'(M, N, P) theo Slide 38, 39
    Point3D getEyePosition() const;

    // Các ma trận thành phần A, B, C, D (Slide 39 - 44)
    Matrix4x4 getMatrixA() const;
    Matrix4x4 getMatrixB() const;
    Matrix4x4 getMatrixC() const;
    Matrix4x4 getMatrixD() const;
    Matrix4x4 getMatrixT() const; // T = A * B * C * D (Slide 45)

    // Biến đổi điểm P(x, y, z) sang hệ quan sát P0(x0, y0, z0) (Slide 45)
    Point3D transformWorldToView(const Point3D& p) const;

    // Chiếu lên màn hình (x', y') (Slide 46, 48)
    bool project(const Point3D& pView, float& outX, float& outY) const;

    void reset();
    void printDetailedMatrices(std::ostream& os) const;

private:
    float m_thetaDeg;
    float m_phiDeg;
    float m_R;
    float m_D;
    ProjectionType m_projType;
};

} // namespace Lab4

#endif // LAB4_VIEWINGTRANSFORM_H
