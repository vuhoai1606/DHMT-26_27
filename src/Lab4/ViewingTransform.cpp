#include "ViewingTransform.h"
#include <cmath>
#include <iomanip>

namespace Lab4 {

Matrix4x4::Matrix4x4() {
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            m[i][j] = 0.0f;
}

Matrix4x4 Matrix4x4::identity() {
    Matrix4x4 mat;
    for (int i = 0; i < 4; ++i) mat.m[i][i] = 1.0f;
    return mat;
}

Matrix4x4 Matrix4x4::operator*(const Matrix4x4& other) const {
    Matrix4x4 res;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += m[i][k] * other.m[k][j];
            }
            res.m[i][j] = sum;
        }
    }
    return res;
}

Point3D Matrix4x4::transformPoint(const Point3D& p) const {
    float x_ = p.x * m[0][0] + p.y * m[1][0] + p.z * m[2][0] + m[3][0];
    float y_ = p.x * m[0][1] + p.y * m[1][1] + p.z * m[2][1] + m[3][1];
    float z_ = p.x * m[0][2] + p.y * m[1][2] + p.z * m[2][2] + m[3][2];
    float w_ = p.x * m[0][3] + p.y * m[1][3] + p.z * m[2][3] + m[3][3];

    if (std::abs(w_) > 1e-6f && std::abs(w_ - 1.0f) > 1e-5f) {
        x_ /= w_; y_ /= w_; z_ /= w_;
    }
    return Point3D(x_, y_, z_);
}

void Matrix4x4::print(std::ostream& os, const std::string& name) const {
    if (!name.empty()) os << "Ma tran " << name << ":\n";
    for (int i = 0; i < 4; ++i) {
        os << "  | ";
        for (int j = 0; j < 4; ++j) {
            os << std::setw(9) << std::fixed << std::setprecision(3) << m[i][j] << " ";
        }
        os << "|\n";
    }
}

// =========================================================================
// VIEWING TRANSFORM
// =========================================================================
ViewingTransform::ViewingTransform()
    : m_thetaDeg(45.0f), m_phiDeg(30.0f), m_R(6.0f), m_D(4.5f),
      m_projType(ProjectionType::PERSPECTIVE) {}

void ViewingTransform::setAngles(float thetaDeg, float phiDeg) {
    m_thetaDeg = thetaDeg;
    m_phiDeg = phiDeg;
    if (m_phiDeg > 89.0f) m_phiDeg = 89.0f;
    if (m_phiDeg < -89.0f) m_phiDeg = -89.0f;
    while (m_thetaDeg >= 360.0f) m_thetaDeg -= 360.0f;
    while (m_thetaDeg < 0.0f) m_thetaDeg += 360.0f;
}

void ViewingTransform::addAngles(float deltaThetaDeg, float deltaPhiDeg) {
    setAngles(m_thetaDeg + deltaThetaDeg, m_phiDeg + deltaPhiDeg);
}

void ViewingTransform::setDistanceR(float r) {
    m_R = (r < 0.2f) ? 0.2f : r;
}

void ViewingTransform::addDistanceR(float deltaR) {
    setDistanceR(m_R + deltaR);
}

void ViewingTransform::setDistanceD(float d) {
    m_D = (d < 0.2f) ? 0.2f : d;
}

void ViewingTransform::addDistanceD(float deltaD) {
    setDistanceD(m_D + deltaD);
}

void ViewingTransform::toggleProjectionType() {
    m_projType = (m_projType == ProjectionType::PERSPECTIVE)
                 ? ProjectionType::PARALLEL : ProjectionType::PERSPECTIVE;
}

Point3D ViewingTransform::getEyePosition() const {
    float th = getThetaRad();
    float ph = getPhiRad();
    float M = m_R * std::cos(th) * std::cos(ph);
    float N = m_R * std::sin(th) * std::cos(ph);
    float P = m_R * std::sin(ph);
    return Point3D(M, N, P);
}

// Ma trận A - Tịnh tiến gốc O thành O'
Matrix4x4 ViewingTransform::getMatrixA() const {
    Point3D eye = getEyePosition();
    Matrix4x4 A = Matrix4x4::identity();
    A.m[3][0] = -eye.x; // -M
    A.m[3][1] = -eye.y; // -N
    A.m[3][2] = -eye.z; // -P
    return A;
}

// Ma trận B - Quay quanh Z1 góc -theta' với theta' = 90 - theta
Matrix4x4 ViewingTransform::getMatrixB() const {
    float th = getThetaRad();
    Matrix4x4 B = Matrix4x4::identity();
    B.m[0][0] =  std::sin(th);
    B.m[0][1] =  std::cos(th);
    B.m[1][0] = -std::cos(th);
    B.m[1][1] =  std::sin(th);
    return B;
}

// Ma trận C - Quay quanh X2 góc 90 + Phi
Matrix4x4 ViewingTransform::getMatrixC() const {
    float ph = getPhiRad();
    Matrix4x4 C = Matrix4x4::identity();
    C.m[1][1] = -std::sin(ph);
    C.m[1][2] = -std::cos(ph);
    C.m[2][1] =  std::cos(ph);
    C.m[2][2] = -std::sin(ph);
    return C;
}

// Ma trận D - Đổi dấu cột X thành hệ bàn tay trái
Matrix4x4 ViewingTransform::getMatrixD() const {
    Matrix4x4 D = Matrix4x4::identity();
    D.m[0][0] = -1.0f;
    return D;
}

// Ma trận tổng hợp T = A * B * C * D
Matrix4x4 ViewingTransform::getMatrixT() const {
    float th = getThetaRad();
    float ph = getPhiRad();
    float sinTh = std::sin(th), cosTh = std::cos(th);
    float sinPh = std::sin(ph), cosPh = std::cos(ph);

    Matrix4x4 T;
    T.m[0][0] = -sinTh;  T.m[0][1] = -cosTh * sinPh;  T.m[0][2] = -cosTh * cosPh;
    T.m[1][0] =  cosTh;  T.m[1][1] = -sinTh * sinPh;  T.m[1][2] = -sinTh * cosPh;
    T.m[2][0] =  0.0f;   T.m[2][1] =  cosPh;          T.m[2][2] = -sinPh;
    T.m[3][0] =  0.0f;   T.m[3][1] =  0.0f;           T.m[3][2] =  m_R;
    T.m[3][3] =  1.0f;
    return T;
}

// Biến đổi toạ độ điểm P(x, y, z) sang hệ quan sát P0(x0, y0, z0)
Point3D ViewingTransform::transformWorldToView(const Point3D& p) const {
    float th = getThetaRad();
    float ph = getPhiRad();
    float sinTh = std::sin(th), cosTh = std::cos(th);
    float sinPh = std::sin(ph), cosPh = std::cos(ph);

    // Công thức tường minh chuẩn xác từ 
    float x0 = -p.x * sinTh + p.y * cosTh;
    float y0 = -p.x * cosTh * sinPh - p.y * sinTh * sinPh + p.z * cosPh;
    float z0 = -p.x * cosTh * cosPh - p.y * sinTh * cosPh - p.z * sinPh + m_R;

    return Point3D(x0, y0, z0);
}

// Phép chiếu lên màn hình
bool ViewingTransform::project(const Point3D& pView, float& outX, float& outY) const {
    if (m_projType == ProjectionType::PERSPECTIVE) {
        // Phối cảnh: x' = x0 * D / z0, y' = y0 * D / z0
        if (pView.z <= 0.1f) return false; // Điểm ở sau mắt
        outX = pView.x * (m_D / pView.z);
        outY = pView.y * (m_D / pView.z);
    } else {
        // Song song: x' = x0, y' = y0
        outX = pView.x;
        outY = pView.y;
    }
    return true;
}

void ViewingTransform::reset() {
    m_thetaDeg = 45.0f;
    m_phiDeg = 30.0f;
    m_R = 6.0f;
    m_D = 4.5f;
    m_projType = ProjectionType::PERSPECTIVE;
}

void ViewingTransform::printDetailedMatrices(std::ostream& os) const {
    os << "\n=======================================================\n";
    os << " MA TRAN HE QUAN SAT T = A*B*C*D   \n";
    os << "=======================================================\n";
    os << " theta = " << m_thetaDeg << " do,  phi = " << m_phiDeg << " do\n";
    os << " Diem nhin R = " << m_R << ",  Man chieu D = " << m_D << "\n";
    os << " Phep chieu: " << getProjectionName() << "\n\n";

    Matrix4x4 T = getMatrixT();
    T.print(os, "T");
    os << "\n Cong thuc:\n";
    os << "   x0 = -x*sin(theta) + y*cos(theta)\n";
    os << "   y0 = -x*cos(theta)*sin(phi) - y*sin(theta)*sin(phi) + z*cos(phi)\n";
    os << "   z0 = -x*cos(theta)*cos(phi) - y*sin(theta)*cos(phi) - z*sin(phi) + R\n";
    os << "=======================================================\n\n";
}

}
