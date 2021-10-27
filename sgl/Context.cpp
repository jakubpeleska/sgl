#define _USE_MATH_DEFINES

#include <cstring>
#include <cmath>
#include "Context.h"
#include <iostream>
Context::Context(int id, int width, int height) {
    this->id = id;
    this->width = width;
    this->height = height;
    _bufferSize = width * height;
    colorBuffer = new float[(int)(3 * width * height)];
    clearColor = { 0, 0, 0, 1 };
    depthBuffer = new float[(int)(width * height)];
    matrixMode = SGL_MODELVIEW;
    isDrawing = false;
    pointSize = 1;
    _viewport = { 0, 0, width / 2, height / 2 };
    _transStacks[0].push(new float[16]);
    _transStacks[1].push(new float[16]);
    currentMatrix = _transStacks[matrixMode].top();
    _viewportMatrix = new float[16];
    transformChanged = true;
    _transformMatrix = new float[16];
    drawColor = { 0,0,0 };
    drawingMode = SGL_POINTS;
    depthEnabled = true;
}

void Context::draw() {
    updateTransformMatrix();
    _transformVAO();
    switch (drawingMode) {
    case SGL_POINTS:
        _drawPoints();
        break;
    case SGL_LINES:
        _drawLines();
        break;
    case SGL_LINE_STRIP:
        _drawLineStrip();
        break;
    case SGL_LINE_LOOP:
        this->_drawLineLoop();
        break;
    case SGL_TRIANGLES:
    case SGL_POLYGON:
    case SGL_AREA_LIGHT:
        break;
    default:
        break;
    }
    this->VAO.clear();
}

void Context::drawCircle(float cx, float cy, float cz, float radius) {
    updateTransformMatrix();

    Vertex center = { cx, cy, cz, 1 };
    transformVertex(_transformMatrix, &center);
    int _cx = center.x, _cy = center.y;
    radius *=
        (float)sqrt((double)_transformMatrix[0] * (double)_transformMatrix[5] -
            (double)_transformMatrix[1] * (double)_transformMatrix[4]);
    int r = radius;
    int deltaX = 3, deltaY = 2 * r - 2;
    int p = 1 - r;
    int x = 0, y = r;
    while (x <= y) {
        _draw8Points(x, y, center);
        if (p >= 0) {
            p -= deltaY;
            deltaY -= 2;
            y--;
        }
        p += deltaX;
        deltaX += 2;
        x++;
    }
}

void Context::drawEllipse(float cx, float cy, float cz, float a, float b) {
    updateTransformMatrix();
    float step = 2 * M_PI / 40;
    Vertex last = { cx + 1 * a, cy, cz, 1 };
    transformVertex(_transformMatrix, &last);
    for (int i = 1; i <= 40; i++) {
        float angle = step * i;
        Vertex v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
        transformVertex(_transformMatrix, &v);
        _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
        last = v;
    }
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to) {
    if (fabs(from - to) >= 2 * M_PI) {
        drawEllipse(cx, cy, cz, radius, radius);
    }
    updateTransformMatrix();
    float angle = from;
    Vertex last = { cx + (float)cos(from) * radius, cy + (float)sin(from) * radius, cz, 1 }, v;
    transformVertex(_transformMatrix, &last);
    if (to < from) {
        float step = -M_PI / 20.0;
        while (angle > to) {
            angle += step;
            v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
            transformVertex(_transformMatrix, &v);
            _drawLine(last.x, last.y,last.z, v.x, v.y, v.z);
            last = v;
        }
    }
    else {
        float step = M_PI / 20.0;
        while (angle < to) {
            angle += step;
            v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
            transformVertex(_transformMatrix, &v);
            _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
            last = v;
        }
    }
    v = { cx + (float)cos(to) * radius, cy + (float)sin(to) * radius, cz, 1 };
    transformVertex(_transformMatrix, &v);
    _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
}

void Context::updateTransformMatrix() {
    if (!transformChanged) return;
    float temp[16];
    matrixMult(temp, _viewportMatrix, _transStacks[1].top());
    matrixMult(_transformMatrix, temp, _transStacks[0].top());
    transformChanged = false;
}

std::stack<float*>* Context::getCurrentStack() {
    return &_transStacks[matrixMode];
}

void Context::setViewportTransform(int x, int y, int width, int height) {
    float halfWidth = width / 2.0;
    float halfHeight = height / 2.0;
    _viewportMatrix[0] = halfWidth;
    _viewportMatrix[5] = halfHeight;
    _viewportMatrix[12] = halfWidth + x;
    _viewportMatrix[13] = halfHeight + y;

    _viewportMatrix[10] = _viewportMatrix[15] = 1;

    _viewportMatrix[1] = _viewportMatrix[2] = _viewportMatrix[3] =
        _viewportMatrix[4] = _viewportMatrix[6] = _viewportMatrix[7] =
        _viewportMatrix[8] = _viewportMatrix[9] = _viewportMatrix[11] =
        _viewportMatrix[14] = 0;
}

Context::~Context(void) {
    delete[] colorBuffer;
    colorBuffer = nullptr;
    delete[] depthBuffer;
    depthBuffer = nullptr;
    delete[] _viewportMatrix;
    _viewportMatrix = nullptr;
    delete[] _transformMatrix;
    _transformMatrix = nullptr;
    while (!_transStacks[0].empty()) {
        delete[] _transStacks[0].top();
        _transStacks[0].pop();
    }
    while (!_transStacks[1].empty()) {
        delete[] _transStacks[1].top();
        _transStacks[1].pop();
    }
}

void Context::_transformVAO() {
    // Parallelization and vector operations possible here
    for (size_t i = 0; i < VAO.size(); i++)
        transformVertex(_transformMatrix, &VAO[i]);
}

int Context::_getIndex(int x, int y, int scale) {
    const int index = (width * y + x) * scale; 
    return (index < 0 || index >= _bufferSize * scale) ? -1 : index;
}

void Context::_drawPoint(int x, int y, int z) {
    const int index = _getIndex(x, y , 3);
    const int depthIdx = index / 3;
    if (depthBuffer[depthIdx] < z) {
        return;
    }
    depthBuffer[depthIdx] = z;
    memcpy(colorBuffer + index * 3, &drawColor, 12);
}

void Context::_drawLine(int x0, int y0, int z0, int x1, int y1, int z1) {
    int deltaX = abs(x1 - x0) << 1, deltaY = abs(y1 - y0) << 1, deltaZ = abs(z1 - z0) << 1;
    int signX = x0 < x1 ? 1 : -1, signY = y0 < y1 ? 1 : -1, signZ = z0 < z1 ? 1 : -1;

    int x = x0, y = y0, z = z0;
    if (deltaX < deltaY && deltaY > deltaZ) {
        int p = deltaX - abs(y1 - y0), 
            p_z = deltaZ - abs(y1 - y0);
        while (y != y1) {
            _drawPoint(x, y, z);
            y += signY;
            if (p >= 0) {
                p -= deltaY;
                x += signX;
            }
            if (p_z >= 0) {
                p_z -= deltaY;
                z += signZ;
            }
            p += deltaX;
            p_z += deltaZ;
        }
    }
    else if (deltaX > deltaY && deltaX > deltaZ){
        int p = deltaY - abs(x1 - x0);
        int p_z = deltaZ - abs(x1 - x0);
        while (x != x1) {
            _drawPoint(x, y, z);
            x += signX;
            if (p >= 0) {
                p -= deltaX;
                y += signY;
            }
            if (p_z >= 0) {
                p_z -= deltaX;
                z += signZ;
            }
            p += deltaY;
            p_z += deltaZ;
        }
    }
    else {
        int p = deltaY - abs(z1 - z0);
        int p_z = deltaX - abs(z1 - z0);
        while (z != z1) {
            _drawPoint(x, y, z);
            z += signZ;
            if (p >= 0) {
                p -= deltaZ;
                y += signY;
            }
            if (p_z >= 0) {
                p_z -= deltaZ;
                x += signX;
            }
            p += deltaY;
            p_z += deltaX;
        }
    }

    /*int x = x0, y = y0, z = z0;
    if (deltaX < deltaY) {
        int p = deltaX - abs(y1 - y0), 
            p_z = deltaZ - abs(y1 - y0);
        while (y != y1) {
            _drawPoint(x, y, z);
            y += signY;
            if (p >= 0) {
                p -= deltaY;
                x += signX;
            }
            p += deltaX;
        }
    }
    else {
        int p = deltaY - abs(x1 - x0);
        while (x != x1) {
            _drawPoint(x, y, z);
            x += signX;
            if (p >= 0) {
                p -= deltaX;
                y += signY;
            }
            p += deltaY;
        }
    }*/
}

void Context::_drawPoints() {
    if (pointSize == 1) {
        for (size_t i = 0; i < VAO.size(); i++) {
            _drawPoint(VAO[i].x, VAO[i].y, VAO[i].z);
        }
    }
    else {
        int offset = pointSize / 2;
        for (size_t i = 0; i < VAO.size(); i++) {
            for (int x = 0; x < pointSize; x++) {
                for (int y = 0; y < pointSize; y++) {
                    _drawPoint(VAO[i].x + x - offset, VAO[i].y + y - offset, VAO[i].z);
                }
            }
        }
    }
}

void Context::_drawLines() {
    const int last = VAO.size() - 1;
    for (int i = 0; i < last; i += 2) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
    }
}

void Context::_drawLineStrip() {
    const int last = VAO.size() - 1;
    for (int i = 0; i < last; i++) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
    }
}

void Context::_drawLineLoop() {
    const int last = VAO.size() - 1;
    for (int i = 0; i < last; i++) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i + 1].z);
    }
    _drawLine(VAO[last].x, VAO[last].y, VAO[last].z, VAO[0].x, VAO[0].y, VAO[0].z);
}

void Context::_draw8Points(int x, int y, Vertex& center) {

        _drawPoint(center.x + x, center.y + y, center.z);
        _drawPoint(center.x - x, center.y + y, center.z);
        _drawPoint(center.x + x, center.y - y, center.z);
        _drawPoint(center.x - x, center.y - y, center.z);
        _drawPoint(center.x + y, center.y + x, center.z);
        _drawPoint(center.x - y, center.y + x, center.z);
        _drawPoint(center.x + y, center.y - x, center.z);
        _drawPoint(center.x - y, center.y - x, center.z);
}

void Context::normalize(Vertex& v) {
    if (!(v.w == 0.0 || v.w == 1.0))
        return;
    float size = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (size == 1.0)
        return;
    v.x /= size;
    v.y /= size;
    v.z /= size;
}

void Context::fromHomogeneous(Vertex& v) {
    if (v.w == 1 || v.w == 0)
        return;
    v.x /= v.w;
    v.y /= v.w;
    v.z /= v.w;
    v.w = 1;
}
