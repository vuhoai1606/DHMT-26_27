#ifndef LAB5_CURVESSURFACES_H
#define LAB5_CURVESSURFACES_H

#include <vector>
#include <string>

namespace Lab5 {

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =========================================================================
// CẤU TRÚC ĐIỂM 3D
// =========================================================================
struct Point3D {
    float x, y, z;
    Point3D(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f) : x(_x), y(_y), z(_z) {}
};

// =========================================================================
// THUẬT TOÁN BEZIER THEO SLIDE CG.5 (TRANG 13, 14, 15)
// =========================================================================
int fact(int n);
float power(float a, int n);
float BernStein(float t, int n, int k);
Point3D TPt(const std::vector<Point3D>& P, float t, int n);

// =========================================================================
// CÁC HÀM VẼ THEO SLIDE CG.5 (VẼ CÁC ĐƯỜNG ĐỒNG MỨC THEO U VÀ V - SLIDE 30, 31)
// =========================================================================

// 5.1 Các mặt có quy tắc
void DrawCylinder(float R = 1.2f, float h = 2.4f);  // Slide 22, 23
void DrawCone(float R = 1.4f, float h = 2.4f);      // Slide 24, 25

// 5.2 Các mặt tròn xoay
void DrawSphere(float R = 1.5f);                                         // Slide 27, 28
void DrawEllipsoid(float Rx = 2.0f, float Ry = 1.3f, float Rz = 0.9f);  // Slide 29
void DrawHyperboloid();                                                  // Slide 29: X=u, Y=v, Z=u^2 - v^2
void DrawToroid(float R = 1.5f, float a = 0.55f);                       // Slide 29

// 5.3 Đường cong Bezier
void DrawBezierCurve(const std::vector<Point3D>& P, int selectedIdx = -1); // Slide 15

// 5.4 Mặt cong Bezier
void DrawBezierSurface(const std::vector<std::vector<Point3D>>& patch, int selU = -1, int selV = -1); // Slide 11

// Vẽ trục toạ độ Oxyz
void DrawAxes(float len = 2.5f);

} // namespace Lab5

#endif // LAB5_CURVESSURFACES_H
