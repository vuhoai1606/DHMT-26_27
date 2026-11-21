#ifndef LAB4_RENDERER_H
#define LAB4_RENDERER_H

#include <windows.h>
#include <GL/gl.h>
#include "Model3D.h"
#include "ViewingTransform.h"

namespace Lab4 {

// =========================================================================
// CHẾ ĐỘ HIỂN THỊ MÔ HÌNH (4.1 WireFrame vs 4.2 Polygon Mesh)
// =========================================================================
enum class RenderMode {
    WIREFRAME    = 1, // 4.1. Khung kết nối
    POLYGON_MESH = 2, // 4.2. Mặt đa giác
    HYBRID       = 3  // Kết hợp cả 2
};

class Renderer {
public:
    Renderer();

    void setRenderMode(RenderMode m) { m_mode = m; }
    RenderMode getRenderMode() const { return m_mode; }

    // Vẽ toàn bộ khung cảnh: Trục OXYZ và Vật thể 3D
    void renderScene(
        int screenW, int screenH,
        const Model3D& model,
        const ViewingTransform& vt,
        float zoomScale
    );

private:
    RenderMode m_mode;

    void drawAxes(int w, int h, const ViewingTransform& vt, float zoom);
    void renderWireframe(int w, int h, const Model3D& model, const ViewingTransform& vt, float zoom);
    void renderPolygonMesh(int w, int h, const Model3D& model, const ViewingTransform& vt, float zoom, bool drawWireOverlay);
};

} // namespace Lab4

#endif // LAB4_RENDERER_H
