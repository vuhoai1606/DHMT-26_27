#include "Renderer.h"
#include <GL/glu.h>
#include <vector>
#include <algorithm>

namespace Lab4 {

Renderer::Renderer() : m_mode(RenderMode::HYBRID) {}

void Renderer::drawAxes(int w, int h, const ViewingTransform& vt, float zoom) {
    float len = 1.8f;
    Point3D O(0, 0, 0), X(len, 0, 0), Y(0, len, 0), Z(0, 0, len);

    Point3D vO = vt.transformWorldToView(O);
    Point3D vX = vt.transformWorldToView(X);
    Point3D vY = vt.transformWorldToView(Y);
    Point3D vZ = vt.transformWorldToView(Z);

    float pOx, pOy, pXx, pXy, pYx, pYy, pZx, pZy;
    if (!vt.project(vO, pOx, pOy)) return;

    float cx = w * 0.5f, cy = h * 0.5f;
    float sOx = cx + pOx * zoom, sOy = cy + pOy * zoom;

    glLineWidth(2.5f);
    glBegin(GL_LINES);

    // Trục X - Đỏ
    if (vt.project(vX, pXx, pXy)) {
        glColor3f(1.0f, 0.25f, 0.25f);
        glVertex2f(sOx, sOy);
        glVertex2f(cx + pXx * zoom, cy + pXy * zoom);
    }
    // Trục Y - Xanh lá
    if (vt.project(vY, pYx, pYy)) {
        glColor3f(0.25f, 1.0f, 0.25f);
        glVertex2f(sOx, sOy);
        glVertex2f(cx + pYx * zoom, cy + pYy * zoom);
    }
    // Trục Z - Xanh dương
    if (vt.project(vZ, pZx, pZy)) {
        glColor3f(0.35f, 0.65f, 1.0f);
        glVertex2f(sOx, sOy);
        glVertex2f(cx + pZx * zoom, cy + pZy * zoom);
    }
    glEnd();
}

// 4.1. Vẽ mô hình khung kết nối (WireFrame)
void Renderer::renderWireframe(int w, int h, const Model3D& model, const ViewingTransform& vt, float zoom) {
    const WireFrame& wf = model.wireframe;
    if (wf.numVertex == 0) return;

    std::vector<float> sx(wf.numVertex + 1), sy(wf.numVertex + 1);
    std::vector<bool> vis(wf.numVertex + 1, false);
    float cx = w * 0.5f, cy = h * 0.5f;

    // Chiếu từng đỉnh
    for (int i = 1; i <= wf.numVertex; ++i) {
        Point3D v = vt.transformWorldToView(wf.vertex[i]);
        float px, py;
        if (vt.project(v, px, py)) {
            sx[i] = cx + px * zoom;
            sy[i] = cy + py * zoom;
            vis[i] = true;
        }
    }

    // Vẽ danh sách các cạnh
    glLineWidth(2.0f);
    glColor3f(1.0f, 0.95f, 0.35f); // Màu vàng tươi
    glBegin(GL_LINES);
    for (int i = 0; i < wf.numEdge; ++i) {
        int b = wf.edge[i].beginP;
        int e = wf.edge[i].endP;
        if (b >= 1 && b <= wf.numVertex && e >= 1 && e <= wf.numVertex) {
            if (vis[b] && vis[e]) {
                glVertex2f(sx[b], sy[b]);
                glVertex2f(sx[e], sy[e]);
            }
        }
    }
    glEnd();

    // Vẽ các đỉnh
    glPointSize(6.0f);
    glColor3f(1.0f, 0.3f, 0.3f); // Chấm đỏ
    glBegin(GL_POINTS);
    for (int i = 1; i <= wf.numVertex; ++i) {
        if (vis[i]) glVertex2f(sx[i], sy[i]);
    }
    glEnd();
}

// 4.2. Vẽ mô hình mặt đa giác (Polygon Mesh)
void Renderer::renderPolygonMesh(int w, int h, const Model3D& model, const ViewingTransform& vt, float zoom, bool drawWireOverlay) {
    const FaceModel& fm = model.faceModel;
    if (fm.numVertex == 0 || fm.numFace == 0) return;

    std::vector<Point3D> viewPts(fm.numVertex + 1);
    std::vector<float> sx(fm.numVertex + 1), sy(fm.numVertex + 1);
    std::vector<bool> vis(fm.numVertex + 1, false);
    float cx = w * 0.5f, cy = h * 0.5f;

    for (int i = 1; i <= fm.numVertex; ++i) {
        viewPts[i] = vt.transformWorldToView(fm.vertex[i]);
        float px, py;
        if (vt.project(viewPts[i], px, py)) {
            sx[i] = cx + px * zoom;
            sy[i] = cy + py * zoom;
            vis[i] = true;
        }
    }

    // Sắp xếp mặt theo thứ tự chiều sâu (Painter's Algorithm: mặt xa vẽ trước, mặt gần vẽ sau)
    struct FaceDepth {
        int idx;
        float avgZ;
    };
    std::vector<FaceDepth> list;
    for (int i = 0; i < fm.numFace; ++i) {
        float sumZ = 0;
        bool ok = true;
        for (int vi : fm.face[i].indexFace) {
            if (vi < 1 || vi > fm.numVertex || !vis[vi]) { ok = false; break; }
            sumZ += viewPts[vi].z;
        }
        if (ok && fm.face[i].nFace > 0) {
            list.push_back({ i, sumZ / fm.face[i].nFace });
        }
    }
    std::sort(list.begin(), list.end(), [](const FaceDepth& a, const FaceDepth& b) {
        return a.avgZ > b.avgZ; // z0 lớn hơn -> xa hơn -> vẽ trước
    });

    // Vẽ từng mặt đa giác
    for (const auto& item : list) {
        const FaceType& ft = fm.face[item.idx];
        glColor3f(ft.color.x, ft.color.y, ft.color.z);
        glBegin(GL_POLYGON);
        for (int vi : ft.indexFace) {
            glVertex2f(sx[vi], sy[vi]);
        }
        glEnd();

        // Viền khung dây sắc nét nếu bật chế độ HYBRID
        if (drawWireOverlay) {
            glLineWidth(1.5f);
            glColor3f(0.12f, 0.12f, 0.15f);
            glBegin(GL_LINE_LOOP);
            for (int vi : ft.indexFace) {
                glVertex2f(sx[vi], sy[vi]);
            }
            glEnd();
        }
    }
}

void Renderer::renderScene(int screenW, int screenH, const Model3D& model, const ViewingTransform& vt, float zoomScale) {
    glViewport(0, 0, screenW, screenH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)screenW, 0.0, (GLdouble)screenH);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Nền màu xám đậm dễ nhìn
    glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Vẽ trục tọa độ O-XYZ
    drawAxes(screenW, screenH, vt, zoomScale);

    // Vẽ mô hình theo chế độ đã chọn
    if (m_mode == RenderMode::WIREFRAME) {
        renderWireframe(screenW, screenH, model, vt, zoomScale);
    } else if (m_mode == RenderMode::POLYGON_MESH) {
        renderPolygonMesh(screenW, screenH, model, vt, zoomScale, false);
    } else {
        renderPolygonMesh(screenW, screenH, model, vt, zoomScale, true);
    }
}

}   
