#include "CurvesSurfaces.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>

namespace Lab5 {

// =========================================================================
// THUẬT TOÁN ĐA THỨC BERNSTEIN VÀ BEZIER (SLIDE CG.5 - TRANG 13, 14, 15)
// =========================================================================

// Slide 13: Giai thừa n!
int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

// Slide 13: Lũy thừa a^n
float power(float a, int n) {
    if (n == 0) return 1.0f;
    return a * power(a, n - 1);
}

// Slide 14: Đa thức Bernstein B_k^n(t) = C_n^k * (1 - t)^(n - k) * t^k
float BernStein(float t, int n, int k) {
    float ckn, kq;
    ckn = (float)fact(n) / ((float)fact(k) * (float)fact(n - k));
    kq = ckn * power(1.0f - t, n - k) * power(t, k);
    return kq;
}

// Slide 14: Tính toạ độ P(t) bằng đa thức Bernstein: P(t) = sum(P_k * B_k^n(t))
Point3D TPt(const std::vector<Point3D>& P, float t, int n) {
    Point3D Pt;
    float B;
    int k;
    Pt.x = 0; Pt.y = 0; Pt.z = 0;
    for (k = 0; k <= n; k++) {
        B = BernStein(t, n, k);
        Pt.x += P[k].x * B;
        Pt.y += P[k].y * B;
        Pt.z += P[k].z * B;
    }
    return Pt;
}

// =========================================================================
// PHƯƠNG PHÁP CHÍNH: VẼ CÁC ĐƯỜNG ĐỒNG MỨC THEO U VÀ V (SLIDE 30, 31)
// =========================================================================

// 5.1 Mặt trụ tròn (Slide 22, 23)
// X(u,v) = R*cos(u), Y(u,v) = R*sin(u), Z(u,v) = v*h
void DrawCylinder(float R, float h) {
    glColor3f(0.0f, 0.9f, 0.8f);
    glLineWidth(1.2f);

    int nu = 36;
    int nv = 12;

    // Họ đường cong u (v cố định, u chạy - các vòng tròn)
    for (int j = 0; j <= nv; j++) {
        float v = (float)j / nv;
        float z = v * h - h * 0.5f;
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < nu; i++) {
            float u = (float)(2.0 * M_PI * i / nu);
            glVertex3f(R * std::cos(u), R * std::sin(u), z);
        }
        glEnd();
    }

    // Họ đường cong v (u cố định, v chạy - các đường sinh thẳng)
    for (int i = 0; i < nu; i += 2) {
        float u = (float)(2.0 * M_PI * i / nu);
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= nv; j++) {
            float v = (float)j / nv;
            float z = v * h - h * 0.5f;
            glVertex3f(R * std::cos(u), R * std::sin(u), z);
        }
        glEnd();
    }
}

// 5.1 Mặt nón tròn (Slide 24, 25)
// X(u,v) = v*R*cos(u), Y(u,v) = v*R*sin(u), Z(u,v) = v*h
void DrawCone(float R, float h) {
    glColor3f(0.2f, 0.9f, 0.5f);
    glLineWidth(1.2f);

    int nu = 36;
    int nv = 12;

    // Họ đường cong u (v cố định, u chạy - các đường tròn đồng tâm)
    for (int j = 0; j <= nv; j++) {
        float v = (float)j / nv;
        float z = v * h - h * 0.5f;
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < nu; i++) {
            float u = (float)(2.0 * M_PI * i / nu);
            glVertex3f(v * R * std::cos(u), v * R * std::sin(u), z);
        }
        glEnd();
    }

    // Họ đường cong v (u cố định, v chạy - các đường sinh từ đỉnh đến đáy)
    for (int i = 0; i < nu; i += 2) {
        float u = (float)(2.0 * M_PI * i / nu);
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= nv; j++) {
            float v = (float)j / nv;
            float z = v * h - h * 0.5f;
            glVertex3f(v * R * std::cos(u), v * R * std::sin(u), z);
        }
        glEnd();
    }
}

// 5.2 Mặt cầu (Slide 27, 28)
// X = R*cos(u)*cos(v), Y = R*sin(u)*cos(v), Z = R*sin(v)
void DrawSphere(float R) {
    glColor3f(0.3f, 0.7f, 1.0f);
    glLineWidth(1.2f);

    int nu = 36;
    int nv = 18;

    // Họ đường cong u (vĩ tuyến - v cố định)
    for (int j = 0; j <= nv; j++) {
        float v = (float)(-M_PI * 0.5 + M_PI * j / nv);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < nu; i++) {
            float u = (float)(2.0 * M_PI * i / nu);
            glVertex3f(R * std::cos(u) * std::cos(v),
                       R * std::sin(u) * std::cos(v),
                       R * std::sin(v));
        }
        glEnd();
    }

    // Họ đường cong v (kinh tuyến - u cố định)
    for (int i = 0; i < nu; i += 2) {
        float u = (float)(2.0 * M_PI * i / nu);
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= nv; j++) {
            float v = (float)(-M_PI * 0.5 + M_PI * j / nv);
            glVertex3f(R * std::cos(u) * std::cos(v),
                       R * std::sin(u) * std::cos(v),
                       R * std::sin(v));
        }
        glEnd();
    }
}

// 5.2 Mặt Ellipsoid (Slide 29)
// X = Rx*cos(u)*cos(v), Y = Ry*sin(u)*cos(v), Z = Rz*sin(v)
void DrawEllipsoid(float Rx, float Ry, float Rz) {
    glColor3f(1.0f, 0.75f, 0.2f);
    glLineWidth(1.2f);

    int nu = 36;
    int nv = 18;

    // Họ đường cong u
    for (int j = 0; j <= nv; j++) {
        float v = (float)(-M_PI * 0.5 + M_PI * j / nv);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < nu; i++) {
            float u = (float)(2.0 * M_PI * i / nu);
            glVertex3f(Rx * std::cos(u) * std::cos(v),
                       Ry * std::sin(u) * std::cos(v),
                       Rz * std::sin(v));
        }
        glEnd();
    }

    // Họ đường cong v
    for (int i = 0; i < nu; i += 2) {
        float u = (float)(2.0 * M_PI * i / nu);
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= nv; j++) {
            float v = (float)(-M_PI * 0.5 + M_PI * j / nv);
            glVertex3f(Rx * std::cos(u) * std::cos(v),
                       Ry * std::sin(u) * std::cos(v),
                       Rz * std::sin(v));
        }
        glEnd();
    }
}

// 5.2 Mặt Hypeboloid (Slide 29)
// X = u, Y = v, Z = u^2 - v^2 với -1 <= u, v <= 1
void DrawHyperboloid() {
    glColor3f(1.0f, 0.4f, 0.6f);
    glLineWidth(1.2f);

    int steps = 24;
    float scale = 1.5f;

    // Họ đường theo u (v cố định)
    for (int j = 0; j <= steps; j++) {
        float v = -1.0f + 2.0f * j / steps;
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= steps; i++) {
            float u = -1.0f + 2.0f * i / steps;
            glVertex3f(u * scale, v * scale, (u * u - v * v) * scale);
        }
        glEnd();
    }

    // Họ đường theo v (u cố định)
    for (int i = 0; i <= steps; i++) {
        float u = -1.0f + 2.0f * i / steps;
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= steps; j++) {
            float v = -1.0f + 2.0f * j / steps;
            glVertex3f(u * scale, v * scale, (u * u - v * v) * scale);
        }
        glEnd();
    }
}

// 5.2 Mặt xuyến Toroid (Slide 29)
// X = (R + a*cos(v))*cos(u), Y = (R + a*cos(v))*sin(u), Z = a*sin(v)
void DrawToroid(float R, float a) {
    glColor3f(0.7f, 0.5f, 1.0f);
    glLineWidth(1.2f);

    int nu = 36;
    int nv = 20;

    // Họ đường theo u (chạy quanh vòng lớn)
    for (int j = 0; j <= nv; j++) {
        float v = (float)(2.0 * M_PI * j / nv);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < nu; i++) {
            float u = (float)(2.0 * M_PI * i / nu);
            glVertex3f((R + a * std::cos(v)) * std::cos(u),
                       (R + a * std::cos(v)) * std::sin(u),
                       a * std::sin(v));
        }
        glEnd();
    }

    // Họ đường theo v (chạy quanh ống nhỏ)
    for (int i = 0; i < nu; i += 2) {
        float u = (float)(2.0 * M_PI * i / nu);
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < nv; j++) {
            float v = (float)(2.0 * M_PI * j / nv);
            glVertex3f((R + a * std::cos(v)) * std::cos(u),
                       (R + a * std::cos(v)) * std::sin(u),
                       a * std::sin(v));
        }
        glEnd();
    }
}

// 5.3 Đường cong Bezier (Slide 15: DrawBezier)
void DrawBezierCurve(const std::vector<Point3D>& P, int selectedIdx) {
    int n = (int)P.size() - 1;
    if (n < 1) return;

    // 1. Vẽ đa giác kiểm soát (Slide 8, 15)
    glColor3f(0.5f, 0.5f, 0.5f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_STRIP);
    for (const auto& pt : P) {
        glVertex3f(pt.x, pt.y, pt.z);
    }
    glEnd();

    // 2. Vẽ đường cong Bezier chia m = 100 đoạn (Slide 15)
    glColor3f(1.0f, 0.9f, 0.1f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    int m = 100;
    float dt = 1.0f / m;
    for (int i = 0; i <= m; i++) {
        float t = i * dt;
        Point3D Pt = TPt(P, t, n);
        glVertex3f(Pt.x, Pt.y, Pt.z);
    }
    glEnd();
    glLineWidth(1.0f);

    // 3. Vẽ các điểm kiểm soát
    for (int i = 0; i <= n; i++) {
        if (i == selectedIdx) {
            glPointSize(10.0f);
            glColor3f(1.0f, 0.2f, 0.2f); // Điểm đang chọn: Đỏ
        } else {
            glPointSize(6.0f);
            glColor3f(0.2f, 0.8f, 1.0f); // Điểm thường: Xanh dương
        }
        glBegin(GL_POINTS);
        glVertex3f(P[i].x, P[i].y, P[i].z);
        glEnd();
    }
}

// 5.4 Mặt cong Bezier (Slide 11)
// P(u, v) = sum_i sum_k P_{i,k} * B_i^m(u) * B_k^n(v)
void DrawBezierSurface(const std::vector<std::vector<Point3D>>& patch, int selU, int selV) {
    int m = (int)patch.size() - 1;
    int n = (int)patch[0].size() - 1;

    // Lambda tính P(u, v) theo công thức Slide 11
    auto evalBezierSurface = [&](float u, float v) -> Point3D {
        Point3D Pt(0.0f, 0.0f, 0.0f);
        for (int i = 0; i <= m; i++) {
            float Bi = BernStein(u, m, i);
            for (int k = 0; k <= n; k++) {
                float Bk = BernStein(v, n, k);
                float weight = Bi * Bk;
                Pt.x += patch[i][k].x * weight;
                Pt.y += patch[i][k].y * weight;
                Pt.z += patch[i][k].z * weight;
            }
        }
        return Pt;
    };

    // 1. Vẽ lưới đa diện kiểm soát
    glColor3f(0.5f, 0.5f, 0.5f);
    glLineWidth(1.0f);
    for (int i = 0; i <= m; i++) {
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= n; j++) glVertex3f(patch[i][j].x, patch[i][j].y, patch[i][j].z);
        glEnd();
    }
    for (int j = 0; j <= n; j++) {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= m; i++) glVertex3f(patch[i][j].x, patch[i][j].y, patch[i][j].z);
        glEnd();
    }

    // 2. Vẽ mặt cong Bezier bằng họ đường đồng mức u và v (Slide 30, 31)
    glColor3f(1.0f, 0.6f, 0.2f);
    glLineWidth(1.5f);
    int samples = 20;
    for (int i = 0; i <= samples; i++) {
        float u = (float)i / samples;
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= samples; j++) {
            float v = (float)j / samples;
            Point3D pt = evalBezierSurface(u, v);
            glVertex3f(pt.x, pt.y, pt.z);
        }
        glEnd();
    }
    for (int j = 0; j <= samples; j++) {
        float v = (float)j / samples;
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= samples; i++) {
            float u = (float)i / samples;
            Point3D pt = evalBezierSurface(u, v);
            glVertex3f(pt.x, pt.y, pt.z);
        }
        glEnd();
    }
    glLineWidth(1.0f);

    // 3. Vẽ các điểm kiểm soát của mặt cong
    for (int i = 0; i <= m; i++) {
        for (int j = 0; j <= n; j++) {
            if (i == selU && j == selV) {
                glPointSize(10.0f);
                glColor3f(1.0f, 0.2f, 0.2f);
            } else {
                glPointSize(6.0f);
                glColor3f(0.2f, 0.8f, 1.0f);
            }
            glBegin(GL_POINTS);
            glVertex3f(patch[i][j].x, patch[i][j].y, patch[i][j].z);
            glEnd();
        }
    }
}

// Vẽ hệ trục toạ độ Oxyz
void DrawAxes(float len) {
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    // Trục X (Đỏ)
    glColor3f(1.0f, 0.2f, 0.2f);
    glVertex3f(0.0f, 0.0f, 0.0f); glVertex3f(len, 0.0f, 0.0f);
    // Trục Y (Xanh lá)
    glColor3f(0.2f, 1.0f, 0.2f);
    glVertex3f(0.0f, 0.0f, 0.0f); glVertex3f(0.0f, len, 0.0f);
    // Trục Z (Xanh dương)
    glColor3f(0.3f, 0.6f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f); glVertex3f(0.0f, 0.0f, len);
    glEnd();
    glLineWidth(1.0f);
}

} // namespace Lab5
