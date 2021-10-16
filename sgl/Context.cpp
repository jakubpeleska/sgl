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
  clearColor = {0, 0, 0, 1};
  depthBuffer = new float[(int)(width * height)];
  matrixMode = SGL_MODELVIEW;
  isDrawing = false;
  pointSize = 1;
  _viewport = {0, 0, width / 2, height / 2};
  _transStacks[0].push(new float[16]);
  _transStacks[1].push(new float[16]);
  currentMatrix = _transStacks[matrixMode].top();
  _viewportMatrix = new float[16];
  _transformMatrix = new float[16];
  drawColor = { 0,0,0 };
  drawingMode = SGL_POINTS;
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
  radius *=
      (float)sqrt((double)_transformMatrix[0] * (double)_transformMatrix[5] -
                  (double)_transformMatrix[1] * (double)_transformMatrix[4]);
  int p = -radius;
  int x = radius;
  int y = 0;
  while (x >= y)
  {
    _draw8Points(x, y, center.x, center.y);
    p += (y << 1) + 1;
    y++;
    if (p >= 0)
    {
      x--;
      p -= x << 1;
    }
  }


  //int _x = 0, _y = TO_INT(radius);
  //int p = TO_INT( radius - 1);
  //int deltaX = 3, deltaY = TO_INT(2 * radius - 2);
  //while (_x <= _y) {
  //  _draw8Points(_x, _y, center.x, center.y);
  //  if (p >= 0) {
  //    p -= deltaY;
  //    deltaY -= 2;
  //    _y--;
  //  }
  //  p += deltaX;
  //  deltaX += 2;
  //  _x++;
  //}

  /*float x = 0, y = radius;
  float p = 3.0f - 2.0f * radius;
  float fourX = 0, fourY = 4 * radius;
  while (x <= y) {
    _draw8Points(x, y, center.x, center.y);
    p += fourX + 6;
    fourX += 4;
    x += 1;
    if (p > 0) {
      p -= fourY + 4;
      fourY -= 4;
      y -= 1;
    }
  }*/
}

void Context::drawEllipse(float cx, float cy, float cz, float a, float b) {
  updateTransformMatrix();
  // float aSqr2 = 2 * a * a;
  // float bSqr2 = 2 * b * b;
  // float x = a, y = 0;
  // float deltaX = b * b * (1 - 2 * a);
  // float deltaY = a * a;
  // float p = 0;
  // float limitX = bSqr2 * a;
  // float limitY = 0;
  // while (limitX >= limitY) {
  //	_draw4Points(x, y, cx, cy, cz);
  //	y++;
  //	limitY += aSqr2;
  //	p += deltaY;
  //	deltaY += aSqr2;
  //	if (2 * p + deltaX > 0) {
  //		x--;
  //		limitX -= bSqr2;
  //		p += deltaX;
  //		deltaX += bSqr2;
  //	}
  //}
  // x = 0, y = b;
  // deltaX = b * b;
  // deltaY = a * a * (1 - 2 * b);
  // p = 0;
  // limitX = 0;
  // limitY = aSqr2 * b;
  // while (limitX <= limitY) {
  //	_draw4Points(x, y, cx, cy, cz);
  //	x++;
  //	limitX += bSqr2;
  //	p += deltaX;
  //	deltaX += bSqr2;
  //	if (2 * p + deltaY > 0) {
  //		y--;
  //		limitY -= aSqr2;
  //		p += deltaY;
  //		deltaY += aSqr2;
  //	}
  //}

  float step = 2 * M_PI / 40;
  Vertex last = { cx + 1 * a, cy, cz, 1 };
  transformVertex(_transformMatrix, &last);
  for (int i = 1; i <= 40; i++) {
    float angle = step * i;
    Vertex v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
    transformVertex(_transformMatrix, &v);
    _drawLine(last.x, last.y, v.x, v.y);
    last = v;
  }
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to) {
  /*updateTransformMatrix();
  float step = fabs(to - from) / 40.0;
  Vertex last = { cx + (float)cos(from) * radius, cy + (float)sin(from) * radius, cz, 1 };
  transformVertex(_transformMatrix, &last);
  for (int i = 1; i <= 40; i++) {
    float angle = step * i + from;
    Vertex v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
    transformVertex(_transformMatrix, &v);
    _drawLine(last.x, last.y, v.x, v.y);
    last = v;
  }*/

  updateTransformMatrix();
  float step = M_PI / 20.0;
  float angle = from;
  Vertex last = { cx + (float)cos(from) * radius, cy + (float)sin(from) * radius, cz, 1 };
  transformVertex(_transformMatrix, &last);
  while(angle < to) {
    angle += step;
    Vertex v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
    transformVertex(_transformMatrix, &v);
    _drawLine(last.x, last.y, v.x, v.y);
    last = v;
  }
  Vertex v = { cx + (float)cos(to) * radius, cy + (float)sin(to) * radius, cz, 1 };
  transformVertex(_transformMatrix, &v);
  _drawLine(last.x, last.y, v.x, v.y);
    
    /*float fi = to - from;
    float cosF = cos(from);
    float sinF = sin(from);
    updateTransformMatrix();
    std::cout << from << " " << to * 90 / acos(0) << " " << fi << std::endl;
    Vertex center = { cx, cy, cz, 1 };
    transformVertex(_transformMatrix, &center);
    radius *=
        (float)sqrt((double)_transformMatrix[0] * (double)_transformMatrix[5] -
            (double)_transformMatrix[1] * (double)_transformMatrix[4]);
    int p = -radius;
    int x = radius;
    int y = 0;
    while (x >= y)
    {
        if (checkFidelityToArc(fi, radius, x, y)) {
            _drawPoint(center.x + (x*cosF - y*sinF), center.y + (x*sinF + y*cosF));
        }
        if (checkFidelityToArc(fi, radius, x, -y)) {
            _drawPoint(center.x + (x * cosF - y * sinF), center.y - (x * sinF + y * cosF));
        }
        if (checkFidelityToArc(fi, radius, -x, y)) {
            _drawPoint(center.x - (x * cosF - y * sinF), center.y + (x * sinF + y * cosF));
        }
        if (checkFidelityToArc(fi, radius, -x, -y)) {
            _drawPoint(center.x - (x * cosF - y * sinF), center.y - (x * sinF + y * cosF));
        }
        if (checkFidelityToArc(fi, radius, y, x)) {
            _drawPoint(center.x + (x * sinF + y * cosF), center.y + (x * cosF - y * sinF));
        }
        if (checkFidelityToArc(fi, radius, -y, x)) {
            _drawPoint(center.x - (x * sinF + y * cosF), center.y + (x * cosF - y * sinF));
        }
        if (checkFidelityToArc(fi, radius, y, -x)) {
            _drawPoint(center.x + (x * sinF + y * cosF), center.y - (x * cosF - y * sinF));
        }
        if (checkFidelityToArc(fi, radius, -y, -x)) {
            _drawPoint(center.x - (x * sinF + y * cosF), center.y - (x * cosF - y * sinF));
        }

        p += (y << 1) + 1;
        y++;
        if (p >= 0)
        {
            x--;
            p -= x << 1;
        }
    }*/
}

void Context::updateTransformMatrix() {
  float temp[16];
  matrixMult(temp, _viewportMatrix, _transStacks[1].top());
  matrixMult(_transformMatrix, temp, _transStacks[0].top());
}

std::stack<float *> *Context::getCurrentStack() {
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

void Context::_drawPoint(int x, int y) {
  const int index = (width * y + x) * 3;
  if (index < 0 || index >= _bufferSize * 3)
    return;
  memcpy(colorBuffer + index, &drawColor, 12);
}

void Context::_drawLine(int x0, int y0, int x1, int y1) {
  int deltaX = abs(x1 - x0)*2, deltaY = abs(y1 - y0)*2;
  int signX = x0 < x1 ? 1 : -1, signY = y0 < y1 ? 1 : -1;
  
  int x = x0, y = y0;
  if (deltaX < deltaY) {
    int p = deltaX - abs(y1 - y0);
    while (y != y1) {
      _drawPoint(x, y);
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
      _drawPoint(x, y);
      x += signX;
      if (p >= 0) {
        p -= deltaX;
        y += signY;
      }
      p += deltaY;
    }
  }

  
}

void Context::_drawPoints() {
  if (pointSize == 1) {
    for (size_t i = 0; i < VAO.size(); i++) {
      _drawPoint(VAO[i].x, VAO[i].y);
    }
  } else {
    int offset = pointSize / 2;
    for (size_t i = 0; i < VAO.size(); i++) {
      for (int x = 0; x < pointSize; x++) {
        for (int y = 0; y < pointSize; y++) {
          _drawPoint(VAO[i].x + x - offset, VAO[i].y + y - offset);
        }
      }
    }
  }
}

void Context::_drawLines() {
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i += 2) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
  }
}

void Context::_drawLineStrip() {
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i++) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
  }
}

void Context::_drawLineLoop() {
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i++) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
  }
  _drawLine(VAO[last].x, VAO[last].y, VAO[0].x, VAO[0].y);
}

void Context::_draw4Points(int x, int y, float cx, float cy, float cz) {
  Vertex v1 = { cx + x, cy + y, cz, 1 }; 
  Vertex v2 = { cx - x, cy + y, cz, 1 };
  Vertex v3 = { cx + x, cy - y, cz, 1 };
  Vertex v4 = { cx - x, cy - y, cz, 1 };
  transformVertex(_transformMatrix, &v1);
  transformVertex(_transformMatrix, &v2);
  transformVertex(_transformMatrix, &v3);
  transformVertex(_transformMatrix, &v4);
  _drawPoint(v1.x, v1.y);
  _drawPoint(v2.x, v2.y);
  _drawPoint(v3.x, v3.y);
  _drawPoint(v4.x, v4.y);
}

void Context::_draw8Points(int x, int y, int cx, int cy) {
  _drawPoint(cx + x, cy + y);
  _drawPoint(cx - x, cy + y);
  _drawPoint(cx + x, cy - y);
  _drawPoint(cx - x, cy - y);
  _drawPoint(cx + y, cy + x);
  _drawPoint(cx - y, cy + x);
  _drawPoint(cx + y, cy - x);
  _drawPoint(cx - y, cy - x);
}

void Context::normalize(Vertex &v) {
  if (!(v.w == 0.0 || v.w == 1.0))
    return;
  float size = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  if (size == 1.0)
    return;
  v.x /= size;
  v.y /= size;
  v.z /= size;
}

void Context::fromHommogenous(Vertex &v) {
  if (v.w == 1 || v.w == 0)
    return;
  v.x /= v.w;
  v.y /= v.w;
  v.z /= v.w;
  v.w = 1;
}
