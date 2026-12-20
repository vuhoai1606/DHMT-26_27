#include "Shading.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>
#include <algorithm>
#include <limits>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Lab7 {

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

inline Vec3 normalize(const Vec3& v) {
    float len = std::sqrt(dot(v, v));
    if (len < 1e-7f) return Vec3(0.0f, 0.0f, 1.0f);
    return Vec3(v.x / len, v.y / len, v.z / len);
}

inline float clamp01(float v) {
    return (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
}

inline Vec3 lerpVec3(const Vec3& a, const Vec3& b, float t) {
    return Vec3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
}

inline ColorF lerpColor(const ColorF& a, const ColorF& b, float t) {
    return ColorF(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t);
}

Vec3 rotateVec(const Vec3& p, const Camera& cam) {
    float ry = degToRad(cam.rotY);
    float rx = degToRad(cam.rotX);

    float cosY = std::cos(ry), sinY = std::sin(ry);
    float x1 = p.x * cosY + p.z * sinY;
    float y1 = p.y;
    float z1 = -p.x * sinY + p.z * cosY;

    float cosX = std::cos(rx), sinX = std::sin(rx);
    float x2 = x1;
    float y2 = y1 * cosX - z1 * sinX;
    float z2 = y1 * sinX + z1 * cosX;
    return Vec3(x2, y2, z2);
}

struct ScreenVert {
    float sx, sy, sz; // Tọa độ màn hình + độ sâu tuyến tính
    Vec3 worldPos;    // Tọa độ 3D trong không gian xoay
    Vec3 normal;      // Pháp tuyến
    ColorF color;     // Màu tính tại đỉnh (cho Gouraud)
    bool valid;
};

ScreenVert projectVertex(const Vec3& rotPos, const Vec3& rotNormal, const Camera& cam, int w, int h) {
    ScreenVert sv;
    sv.worldPos = rotPos;
    sv.normal = rotNormal;
    sv.color = ColorF(0, 0, 0);

    float zCam = cam.distance - rotPos.z;
    const float nearPlane = 0.2f;
    if (zCam <= nearPlane) {
        sv.valid = false;
        sv.sx = sv.sy = sv.sz = 0.0f;
        return sv;
    }
    sv.valid = true;
    sv.sx = w * 0.5f + (rotPos.x / zCam) * cam.fovScale;
    sv.sy = h * 0.5f + (rotPos.y / zCam) * cam.fovScale;
    sv.sz = 1.0f - (nearPlane / zCam);
    return sv;
}

// Công thức chiếu sáng Lambert (Slide 25): I = Ia*ka + Is*kd*cos(theta)
ColorF evalLambert(const Vec3& pos, const Vec3& unitNormal, const ColorF& baseColor, const Light& light) {
    Vec3 L = normalize(light.pos - pos);
    float cosTheta = std::max(0.0f, dot(unitNormal, L));
    float intensity = light.Ia * light.ka + light.Is * light.kd * cosTheta;
    return ColorF(
        clamp01(baseColor.r * intensity),
        clamp01(baseColor.g * intensity),
        clamp01(baseColor.b * intensity)
    );
}

// Công thức chiếu sáng đầy đủ (môi trường + khuếch tán Lambert + phản xạ gương) dùng cho Gouraud & Phong
ColorF evalFullLighting(const Vec3& pos, const Vec3& unitNormal, const Vec3& eyePos,
                        const ColorF& baseColor, const Light& light) {
    Vec3 L = normalize(light.pos - pos);
    Vec3 V = normalize(eyePos - pos);
    float ndotl = std::max(0.0f, dot(unitNormal, L));

    float diff = light.Ia * light.ka + light.Is * light.kd * ndotl;
    float spec = 0.0f;
    if (ndotl > 0.0f) {
        Vec3 R = normalize(unitNormal * (2.0f * ndotl) - L);
        float rdotv = std::max(0.0f, dot(R, V));
        spec = light.Is * light.ks * std::pow(rdotv, light.shininess);
    }

    return ColorF(
        clamp01(baseColor.r * diff + spec),
        clamp01(baseColor.g * diff + spec),
        clamp01(baseColor.b * diff + spec)
    );
}

enum class ShadingMode { LAMBERT, GOURAUD, PHONG };

// Quét tam giác theo dòng quét cho cả 3 thuật toán tô bóng
void rasterizeShadedTriangle(Framebuffer& fb, const ScreenVert& p0, const ScreenVert& p1,
                             const ScreenVert& p2, ShadingMode mode, const ColorF& flatColor,
                             const ColorF& baseColor, const Light& light, const Vec3& eyePos) {
    // Phương trình mặt phẳng để nội suy z-buffer
    Vec3 e1(p1.sx - p0.sx, p1.sy - p0.sy, p1.sz - p0.sz);
    Vec3 e2(p2.sx - p0.sx, p2.sy - p0.sy, p2.sz - p0.sz);
    Vec3 pn = cross(e1, e2);
    float A = pn.x, B = pn.y, C = pn.z;
    if (std::abs(C) < 1e-8f) return;
    float D = -(A * p0.sx + B * p0.sy + C * p0.sz);
    float dz = -A / C;

    ScreenVert v0 = p0, v1 = p1, v2 = p2;
    if (v0.sy > v1.sy) std::swap(v0, v1);
    if (v0.sy > v2.sy) std::swap(v0, v2);
    if (v1.sy > v2.sy) std::swap(v1, v2);

    int yStart = std::max(0, static_cast<int>(std::ceil(v0.sy - 0.5f)));
    int yEnd   = std::min(fb.height - 1, static_cast<int>(std::floor(v2.sy - 0.5f)));

    auto edgeT = [](const ScreenVert& a, const ScreenVert& b, float y) -> float {
        float dy = b.sy - a.sy;
        return (std::abs(dy) > 1e-6f) ? clamp01((y - a.sy) / dy) : 0.0f;
    };

    for (int y = yStart; y <= yEnd; ++y) {
        float yf = y + 0.5f;

        // Cạnh dài (v0 -> v2)
        float tLong = edgeT(v0, v2, yf);
        float xL = v0.sx + (v2.sx - v0.sx) * tLong;
        ColorF cL = lerpColor(v0.color, v2.color, tLong);
        Vec3 nL   = lerpVec3(v0.normal, v2.normal, tLong);
        Vec3 pL   = lerpVec3(v0.worldPos, v2.worldPos, tLong);

        // Cạnh ngắn (v0 -> v1 hoặc v1 -> v2)
        const ScreenVert& sa = (yf < v1.sy) ? v0 : v1;
        const ScreenVert& sb = (yf < v1.sy) ? v1 : v2;
        float tShort = edgeT(sa, sb, yf);
        float xR = sa.sx + (sb.sx - sa.sx) * tShort;
        ColorF cR = lerpColor(sa.color, sb.color, tShort);
        Vec3 nR   = lerpVec3(sa.normal, sb.normal, tShort);
        Vec3 pR   = lerpVec3(sa.worldPos, sb.worldPos, tShort);

        if (xL > xR) {
            std::swap(xL, xR);
            std::swap(cL, cR);
            std::swap(nL, nR);
            std::swap(pL, pR);
        }

        int xStart = std::max(0, static_cast<int>(std::ceil(xL - 0.5f)));
        int xEnd   = std::min(fb.width - 1, static_cast<int>(std::floor(xR - 0.5f)));
        if (xStart > xEnd) continue;

        float z = -(A * (xStart + 0.5f) + B * yf + D) / C;
        float span = xR - xL;
        float invSpan = (span > 1e-5f) ? (1.0f / span) : 0.0f;
        int rowOffset = y * fb.width;

        for (int x = xStart; x <= xEnd; ++x) {
            int idx = rowOffset + x;
            if (z < fb.depthBuf[idx]) {
                fb.depthBuf[idx] = z;

                if (mode == ShadingMode::LAMBERT) {
                    fb.setPixel(x, y, flatColor.r, flatColor.g, flatColor.b);
                } else if (mode == ShadingMode::GOURAUD) {
                    // Slide 30: Nội suy tuyến tính cường độ sáng theo dòng quét
                    float tx = clamp01(((x + 0.5f) - xL) * invSpan);
                    ColorF c = lerpColor(cL, cR, tx);
                    fb.setPixel(x, y, c.r, c.g, c.b);
                } else {
                    // Slide 32-33: Nội suy véctơ pháp tuyến N_M rồi tính cường độ sáng tại từng pixel
                    float tx = clamp01(((x + 0.5f) - xL) * invSpan);
                    Vec3 N = normalize(lerpVec3(nL, nR, tx));
                    Vec3 P = lerpVec3(pL, pR, tx);
                    ColorF c = evalFullLighting(P, N, eyePos, baseColor, light);
                    fb.setPixel(x, y, c.r, c.g, c.b);
                }
            }
            z += dz;
        }
    }
}

void drawLightIndicator(Framebuffer& fb, const Camera& cam, const Light& light) {
    ScreenVert lv = projectVertex(light.pos, Vec3(0, 0, 1), cam, fb.width, fb.height);
    if (!lv.valid) return;
    int cx = static_cast<int>(std::round(lv.sx));
    int cy = static_cast<int>(std::round(lv.sy));
    const int rad = 6;
    for (int dy = -rad; dy <= rad; ++dy) {
        for (int dx = -rad; dx <= rad; ++dx) {
            if (dx * dx + dy * dy <= rad * rad) {
                int px = cx + dx, py = cy + dy;
                if (px >= 0 && px < fb.width && py >= 0 && py < fb.height) {
                    if (lv.sz < fb.depthBuf[py * fb.width + px]) {
                        fb.setPixel(px, py, 1.0f, 0.95f, 0.4f);
                    }
                }
            }
        }
    }
}

} // namespace

// =========================================================================
// FRAMEBUFFER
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

void Framebuffer::clear(unsigned char r, unsigned char g, unsigned char b) {
    int total = width * height;
    for (int i = 0; i < total; ++i) {
        colorBuf[i * 3 + 0] = r;
        colorBuf[i * 3 + 1] = g;
        colorBuf[i * 3 + 2] = b;
        depthBuf[i] = std::numeric_limits<float>::max();
    }
}

void Framebuffer::setPixel(int x, int y, float r, float g, float b) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    int idx = (y * width + x) * 3;
    colorBuf[idx + 0] = static_cast<unsigned char>(clamp01(r) * 255.0f + 0.5f);
    colorBuf[idx + 1] = static_cast<unsigned char>(clamp01(g) * 255.0f + 0.5f);
    colorBuf[idx + 2] = static_cast<unsigned char>(clamp01(b) * 255.0f + 0.5f);
}

void Framebuffer::renderGL() const {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glRasterPos2i(0, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, colorBuf.data());
}

// =========================================================================
// TÍNH PHÁP TUYẾN MẶT VÀ PHÁP TUYẾN TRUNG BÌNH TẠI ĐỈNH (SLIDE 28, 29)
// =========================================================================
void computeNormals(Mesh& mesh) {
    mesh.faceNormals.resize(mesh.triangles.size());
    mesh.vertexNormals.assign(mesh.vertices.size(), Vec3(0.0f, 0.0f, 0.0f));
    std::vector<int> adjCount(mesh.vertices.size(), 0);

    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& t = mesh.triangles[i];
        const Vec3& p0 = mesh.vertices[t.i0];
        const Vec3& p1 = mesh.vertices[t.i1];
        const Vec3& p2 = mesh.vertices[t.i2];

        Vec3 nf = normalize(cross(p1 - p0, p2 - p0));
        mesh.faceNormals[i] = nf;

        mesh.vertexNormals[t.i0] = mesh.vertexNormals[t.i0] + nf;
        mesh.vertexNormals[t.i1] = mesh.vertexNormals[t.i1] + nf;
        mesh.vertexNormals[t.i2] = mesh.vertexNormals[t.i2] + nf;
        adjCount[t.i0]++;
        adjCount[t.i1]++;
        adjCount[t.i2]++;
    }

    // Slide 29: n_p = (n_1 + n_2 + ... + n_k) / k rồi chuẩn hoá đơn vị
    for (size_t v = 0; v < mesh.vertices.size(); ++v) {
        if (adjCount[v] > 0) {
            Vec3 avg = mesh.vertexNormals[v] * (1.0f / static_cast<float>(adjCount[v]));
            mesh.vertexNormals[v] = normalize(avg);
        }
    }
}

// =========================================================================
// TẠO CÁC VẬT THỂ MẶT CONG (CHIA SẺ ĐỈNH CHUNG ĐỂ NỘI SUY MỊN)
// =========================================================================
Mesh createSphereMesh(float radius, int stacks, int slices) {
    Mesh m;
    m.name = "Mat Cau (Sphere)";
    m.baseColor = ColorF(0.25f, 0.65f, 0.95f);

    int topIdx = 0;
    int botIdx = 1;
    m.vertices.push_back(Vec3(0.0f, radius, 0.0f));
    m.vertices.push_back(Vec3(0.0f, -radius, 0.0f));

    for (int r = 1; r < stacks; ++r) {
        float phi = static_cast<float>(M_PI * 0.5 - M_PI * r / stacks);
        float y = radius * std::sin(phi);
        float rc = radius * std::cos(phi);
        for (int s = 0; s < slices; ++s) {
            float theta = static_cast<float>(2.0 * M_PI * s / slices);
            m.vertices.push_back(Vec3(rc * std::cos(theta), y, -rc * std::sin(theta)));
        }
    }

    auto ringIdx = [slices](int r, int s) -> int {
        return 2 + (r - 1) * slices + (s % slices);
    };

    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ topIdx, ringIdx(1, s), ringIdx(1, s + 1) });
    }
    for (int r = 1; r < stacks - 1; ++r) {
        for (int s = 0; s < slices; ++s) {
            int v00 = ringIdx(r, s);
            int v01 = ringIdx(r, s + 1);
            int v10 = ringIdx(r + 1, s);
            int v11 = ringIdx(r + 1, s + 1);
            m.triangles.push_back({ v00, v10, v11 });
            m.triangles.push_back({ v00, v11, v01 });
        }
    }
    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ botIdx, ringIdx(stacks - 1, s + 1), ringIdx(stacks - 1, s) });
    }

    computeNormals(m);
    return m;
}

Mesh createToroidMesh(float R, float a, int nu, int nv) {
    Mesh m;
    m.name = "Mat Xuyen (Toroid)";
    m.baseColor = ColorF(0.92f, 0.52f, 0.25f);

    for (int i = 0; i < nu; ++i) {
        float u = static_cast<float>(2.0 * M_PI * i / nu);
        for (int j = 0; j < nv; ++j) {
            float v = static_cast<float>(2.0 * M_PI * j / nv);
            float rc = R + a * std::cos(v);
            float y = a * std::sin(v);
            m.vertices.push_back(Vec3(rc * std::cos(u), y, -rc * std::sin(u)));
        }
    }

    auto idx = [nu, nv](int i, int j) -> int {
        return (i % nu) * nv + (j % nv);
    };
    for (int i = 0; i < nu; ++i) {
        for (int j = 0; j < nv; ++j) {
            int v00 = idx(i, j);
            int v10 = idx(i + 1, j);
            int v01 = idx(i, j + 1);
            int v11 = idx(i + 1, j + 1);
            m.triangles.push_back({ v00, v10, v11 });
            m.triangles.push_back({ v00, v11, v01 });
        }
    }

    computeNormals(m);
    return m;
}

Mesh createCylinderMesh(float radius, float height, int slices) {
    Mesh m;
    m.name = "Mat Tru (Cylinder)";
    m.baseColor = ColorF(0.25f, 0.82f, 0.65f);

    float yBot = -height * 0.5f;
    float yTop = height * 0.5f;
    int stacks = 6;

    // Đỉnh thân trụ (chia sẻ giữa các vòng ngang để mặt bên tô mịn)
    for (int r = 0; r <= stacks; ++r) {
        float y = yBot + height * (static_cast<float>(r) / stacks);
        for (int s = 0; s < slices; ++s) {
            float u = static_cast<float>(2.0 * M_PI * s / slices);
            m.vertices.push_back(Vec3(radius * std::cos(u), y, -radius * std::sin(u)));
        }
    }
    auto sideIdx = [slices](int r, int s) -> int {
        return r * slices + (s % slices);
    };
    for (int r = 0; r < stacks; ++r) {
        for (int s = 0; s < slices; ++s) {
            int v00 = sideIdx(r, s);
            int v10 = sideIdx(r + 1, s);
            int v01 = sideIdx(r, s + 1);
            int v11 = sideIdx(r + 1, s + 1);
            m.triangles.push_back({ v00, v01, v11 });
            m.triangles.push_back({ v00, v11, v10 });
        }
    }

    // Nắp trên và đáy tách đỉnh riêng để giữ cạnh sắc nét
    int topCenter = static_cast<int>(m.vertices.size());
    m.vertices.push_back(Vec3(0.0f, yTop, 0.0f));
    int topRingStart = static_cast<int>(m.vertices.size());
    for (int s = 0; s < slices; ++s) {
        float u = static_cast<float>(2.0 * M_PI * s / slices);
        m.vertices.push_back(Vec3(radius * std::cos(u), yTop, -radius * std::sin(u)));
    }
    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ topCenter, topRingStart + s, topRingStart + ((s + 1) % slices) });
    }

    int botCenter = static_cast<int>(m.vertices.size());
    m.vertices.push_back(Vec3(0.0f, yBot, 0.0f));
    int botRingStart = static_cast<int>(m.vertices.size());
    for (int s = 0; s < slices; ++s) {
        float u = static_cast<float>(2.0 * M_PI * s / slices);
        m.vertices.push_back(Vec3(radius * std::cos(u), yBot, -radius * std::sin(u)));
    }
    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ botCenter, botRingStart + ((s + 1) % slices), botRingStart + s });
    }

    computeNormals(m);
    return m;
}

Mesh createConeMesh(float radius, float height, int slices) {
    Mesh m;
    m.name = "Mat Non (Cone)";
    m.baseColor = ColorF(0.68f, 0.52f, 0.95f);

    float yBot = -height * 0.5f;
    float yTop = height * 0.5f;
    int stacks = 6;

    for (int r = 0; r < stacks; ++r) {
        float t = static_cast<float>(r) / stacks;
        float y = yBot + height * t;
        float rc = radius * (1.0f - t);
        for (int s = 0; s < slices; ++s) {
            float u = static_cast<float>(2.0 * M_PI * s / slices);
            m.vertices.push_back(Vec3(rc * std::cos(u), y, -rc * std::sin(u)));
        }
    }
    int apexIdx = static_cast<int>(m.vertices.size());
    m.vertices.push_back(Vec3(0.0f, yTop, 0.0f));

    auto sideIdx = [slices](int r, int s) -> int {
        return r * slices + (s % slices);
    };
    for (int r = 0; r < stacks - 1; ++r) {
        for (int s = 0; s < slices; ++s) {
            int v00 = sideIdx(r, s);
            int v10 = sideIdx(r + 1, s);
            int v01 = sideIdx(r, s + 1);
            int v11 = sideIdx(r + 1, s + 1);
            m.triangles.push_back({ v00, v01, v11 });
            m.triangles.push_back({ v00, v11, v10 });
        }
    }
    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ sideIdx(stacks - 1, s), sideIdx(stacks - 1, s + 1), apexIdx });
    }

    // Đáy nón tách riêng để giữ mép đáy phẳng
    int botCenter = static_cast<int>(m.vertices.size());
    m.vertices.push_back(Vec3(0.0f, yBot, 0.0f));
    int botRingStart = static_cast<int>(m.vertices.size());
    for (int s = 0; s < slices; ++s) {
        float u = static_cast<float>(2.0 * M_PI * s / slices);
        m.vertices.push_back(Vec3(radius * std::cos(u), yBot, -radius * std::sin(u)));
    }
    for (int s = 0; s < slices; ++s) {
        m.triangles.push_back({ botCenter, botRingStart + ((s + 1) % slices), botRingStart + s });
    }

    computeNormals(m);
    return m;
}

// =========================================================================
// 7.1, 7.2, 7.3: CÀI ĐẶT 3 THUẬT TOÁN TÔ BÓNG
// =========================================================================
static void renderMeshWithShading(Framebuffer& fb, const Mesh& mesh, const Camera& cam,
                                  const Light& light, ShadingMode mode) {
    fb.clear(22, 26, 34);

    Vec3 eyePos(0.0f, 0.0f, cam.distance);
    int nV = static_cast<int>(mesh.vertices.size());
    std::vector<ScreenVert> sv(nV);

    for (int i = 0; i < nV; ++i) {
        Vec3 rotP = rotateVec(mesh.vertices[i], cam);
        Vec3 rotN = normalize(rotateVec(mesh.vertexNormals[i], cam));
        sv[i] = projectVertex(rotP, rotN, cam, fb.width, fb.height);

        // Với Gouraud: tính trước cường độ sáng tại từng đỉnh (Slide 28 - 30)
        if (mode == ShadingMode::GOURAUD && sv[i].valid) {
            sv[i].color = evalFullLighting(rotP, rotN, eyePos, mesh.baseColor, light);
        }
    }

    for (size_t f = 0; f < mesh.triangles.size(); ++f) {
        const Triangle& t = mesh.triangles[f];
        const ScreenVert& p0 = sv[t.i0];
        const ScreenVert& p1 = sv[t.i1];
        const ScreenVert& p2 = sv[t.i2];
        if (!p0.valid || !p1.valid || !p2.valid) continue;

        // Back-face culling nhanh
        Vec3 faceN = normalize(cross(p1.worldPos - p0.worldPos, p2.worldPos - p0.worldPos));
        if (dot(eyePos - p0.worldPos, faceN) <= 0.0f) continue;

        ColorF flatCol;
        if (mode == ShadingMode::LAMBERT) {
            // Slide 25-26: Mỗi mặt đa giác dùng chung một cường độ sáng từ pháp tuyến mặt
            Vec3 center = (p0.worldPos + p1.worldPos + p2.worldPos) * (1.0f / 3.0f);
            flatCol = evalLambert(center, faceN, mesh.baseColor, light);
        }

        rasterizeShadedTriangle(fb, p0, p1, p2, mode, flatCol, mesh.baseColor, light, eyePos);
    }

    drawLightIndicator(fb, cam, light);
}

void renderLambert(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light) {
    renderMeshWithShading(fb, mesh, cam, light, ShadingMode::LAMBERT);
}

void renderGouraud(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light) {
    renderMeshWithShading(fb, mesh, cam, light, ShadingMode::GOURAUD);
}

void renderPhong(Framebuffer& fb, const Mesh& mesh, const Camera& cam, const Light& light) {
    renderMeshWithShading(fb, mesh, cam, light, ShadingMode::PHONG);
}

} // namespace Lab7
