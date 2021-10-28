#define _USE_MATH_DEFINES

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <limits>

#include "Context.h"

Context::Context(int id, int width, int height) {
  this->id = id;
  this->width = width;
  this->height = height;
  _bufferSize = width * height;
  colorBuffer = new float[(int)(3 * width * height)];
    clearColor = { 0, 0, 0, 1 };
  depthBuffer = new float[(int)(width * height)];
  std::fill(depthBuffer, depthBuffer + (width * height - 1), 0.0);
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
  _fullTransformMatrix = new float[16];
  drawColor = { 0,0,0 };
  drawingMode = SGL_POINTS;
  areaMode = SGL_FILL;
    depthEnabled = true;
}

void Context::draw() {
  updateTransformMatrix(false);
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
     _drawLineLoop();
    break;
  case SGL_POLYGON:
    _drawPolygon();
    break;
  case SGL_TRIANGLES:
    _drawTriangles();
    break;
  case SGL_AREA_LIGHT:
    break;
  default:
    break;
  }
  VAO.clear();
}

void Context::drawCircle(float cx, float cy, float cz, float radius) {
  updateTransformMatrix(true);

  Vertex center = { cx, cy, cz, 1 };
  transformVertex(&center);

  if (areaMode == SGL_POINT) {
    return _drawCenter(&center);
  }
  radius *=
    (float)sqrt((double)_fullTransformMatrix[0] * (double)_fullTransformMatrix[5] -
      (double)_fullTransformMatrix[1] * (double)_fullTransformMatrix[4]);
  if (areaMode == SGL_LINE) {
    _drawCircleBorder(&center, radius);
  }
  else {
    int r = radius, r_2 = r * r;
    for (int y = -r; y < r; y++)
      for (int x = -r; x < r; x++)
        if (x * x + y * y < r_2)
          _drawPoint(center.x + x, center.y + y, center.z);
  }
}

void Context::drawEllipse(float cx, float cy, float cz, float a, float b) {
  updateTransformMatrix(false);

  if (areaMode == SGL_POINT) {
    Vertex center = { cx,cy,cz, 1 };
    transformVertex(&center);
    return _drawCenter(&center);
  }
  float step = 2 * M_PI / 40;
  Vertex last = { cx + 1 * a, cy, cz, 1 };
  transformVertex(&last);
  if (areaMode == SGL_LINE) {
    for (int i = 1; i <= 40; i++) {
      float angle = step * i;
      Vertex v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
      transformVertex(&v);
      _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
      last = v;
    }
  }
  else {
    std::vector<Vertex> points;
    points.push_back(last);
    for (int i = 1; i < 40; i++) {
      float angle = step * i;
      Vertex v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
      transformVertex(&v);
      points.push_back(v);
    }
    _fillArea(&points);
  }
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to) {
  if(fabs(from-to) >= 2*M_PI){
    drawEllipse(cx, cy, cz, radius, radius);
  }
  updateTransformMatrix(false);
  Vertex center = { cx,cy,cz, 1 };
  switch(areaMode) {
    case SGL_POINT:
      transformVertex(&center);
      return _drawCenter(&center);
    case SGL_LINE: 
      return _drawArcBorder(&center, radius, from, to);
    case SGL_POLYGON:
    default:
      return _drawArcFill(&center, radius, from, to);
  }
}

void Context::updateTransformMatrix(bool fromCircle) {
  if (!transformChanged) return;
  matrixMult(_transformMatrix, _transStacks[1].top(), _transStacks[0].top());
  if(fromCircle)
    matrixMult(_fullTransformMatrix, _viewportMatrix, _transformMatrix);
  transformChanged = false;
}

void Context::transformVertex(Vertex* v) {
  multVertex(_transformMatrix, v);
  fromHomogeneous(v);
  //printf("\nbefore X: %f, Y: %f, Z: %f\n", v->x, v->y, v->z);
  multVertex(_viewportMatrix, v);
  //printf("before X: %f, Y: %f, Z: %f\n", v->x, v->y, v->z);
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
  delete[] _fullTransformMatrix;
  _fullTransformMatrix = nullptr;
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
    transformVertex(&VAO[i]);
}

int Context::_getIndex(int x, int y, int scale) {
    const int index = (width * y + x) * scale; 
    return (index < 0 || index >= _bufferSize * scale) ? -1 : index;
}

void Context::_drawPoint(int x, int y, float z) {
    const int index = _getIndex(x, y , 3);
    if (index < 0) return;
    if (depthEnabled) {
        const int depthIdx = _getIndex(x, y, 1);
        //z = z_dTest_add + z_dTest_mul / z;
        z = 1 - 1 / z;
        if (depthBuffer[depthIdx] > z)
            return;
        depthBuffer[depthIdx] = z;
    }
    memcpy(colorBuffer + index, &drawColor, 12);
}

float Context::_getValueForZBuffer(float z0, float z1, float param) {
    return 1 / (z0 + param * (z1 - z0));
}

void Context::_drawLine(int x0, int y0, float z0, int x1, int y1, float z1) {
    int deltaX = abs(x1 - x0) * 2, deltaY = abs(y1 - y0) * 2;
    int signX = x0 < x1 ? 1 : -1, signY = y0 < y1 ? 1 : -1;
    /*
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
    */

    int x = x0, y = y0;
    float z0_inv = 1 / z0, z1_inv = 1 / z1, z_param = 0, z_step;

    if (deltaX < deltaY) {
        int p = deltaX - abs(y1 - y0);
        z_step = 1 / fabs((float)y0 - (float)y1);
        while (y != y1) {
            _drawPoint(x, y, _getValueForZBuffer(z0_inv, z1_inv, z_param));
            z_param += z_step;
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
        z_step = 1 / fabs((float)x0 - (float)x1);
        while (x != x1) {
            _drawPoint(x, y, _getValueForZBuffer(z0_inv, z1_inv, z_param));
            z_param += z_step;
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

void Context::_drawCenter(Vertex* center) {
  int cx = center->x, cy = center->y;
  if (pointSize == 1) {
    _drawPoint(cx, cy, center->z);
  }
  else {
    int offset = pointSize / 2;
    for (int x = 0; x < pointSize; x++) {
      for (int y = 0; y < pointSize; y++) {
        _drawPoint(cx + x - offset, cy + y - offset, center->z);
      }
    }
  }
}

void Context::_drawLines() {
  if (areaMode == SGL_POINT) {
    return _drawPoints();
  }
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i += 2) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
  }
}

void Context::_drawLineStrip() {
  if (areaMode == SGL_POINT) {
    return _drawPoints();
  }
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i++) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
  }
}

void Context::_drawLineLoop() {
  if (areaMode == SGL_POINT) {
    return _drawPoints();
  }
  const int last = VAO.size() - 1;
  for (int i = 0; i < last; i++) {
        _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i + 1].z);
  }
    _drawLine(VAO[last].x, VAO[last].y, VAO[last].z, VAO[0].x, VAO[0].y, VAO[0].z);
}

void Context::_drawPolygon()
{
    switch (areaMode) {
    case SGL_POINT:
        _drawPoints();
        break;
    case SGL_LINE:
        _drawLineLoop();
        break;
    case SGL_FILL:
    default:
        _fillArea(&VAO);
        break;
    }
}

void Context::_draw8Points(int x, int y, Vertex& center) 
{
    _drawPoint(center.x + x, center.y + y, center.z);
    _drawPoint(center.x - x, center.y + y, center.z);
    _drawPoint(center.x + x, center.y - y, center.z);
    _drawPoint(center.x - x, center.y - y, center.z);
    _drawPoint(center.x + y, center.y + x, center.z);
    _drawPoint(center.x - y, center.y + x, center.z);
    _drawPoint(center.x + y, center.y - x, center.z);
    _drawPoint(center.x - y, center.y - x, center.z);
}

void Context::_drawTriangles() {
  for (int i = 0; i < VAO.size(); i+=3) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
    _drawLine(VAO[i + 1].x, VAO[i + 1].y, VAO[i + 1].z, VAO[i + 2].x, VAO[i + 2].y, VAO[i + 2].z);
    _drawLine(VAO[i + 2].x, VAO[i + 2].y, VAO[i + 2].z, VAO[i].x, VAO[i].y, VAO[i].z);
  }
}

void Context::_drawCircleBorder(Vertex* center, int r)
{
  int _cx = center->x, _cy = center->y;
  int deltaX = 3, deltaY = 2 * r - 2;
  int p = 1 - r;
  int x = 0, y = r;
  while (x <= y) {
    _draw8Points(x, y, *center);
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

void Context::_drawArcBorder(Vertex* center, float radius, float from, float to)
{
  float angle = from;
  Vertex last = { center->x + (float)cos(from) * radius, center->y + (float)sin(from) * radius, center->z, 1 }, v;
  transformVertex(&last);
  if (to < from) {
    float step = -M_PI / 20.0;
    angle += step;
    while (angle > to) {
      v = { center->x + (float)cos(angle) * radius, center->y + (float)sin(angle) * radius, center->z, 1 };
      transformVertex(&v);
      _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
      angle += step;
      last = v;
    }
  }
  else {
    float step = M_PI / 20.0;
    angle += step;
    while (angle < to) {
      v = { center->x + (float)cos(angle) * radius, center->y + (float)sin(angle) * radius, center->z, 1 };
      transformVertex(&v);
      _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
      angle += step;
      last = v;
    }
  }
  v = { center->x + (float)cos(to) * radius, center->y + (float)sin(to) * radius, center->z, 1 };
  transformVertex(&v);
  _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
}

void Context::_drawArcFill(Vertex* center, float radius, float from, float to)
{
  std::vector<Vertex> points;
  float angle = from;
  Vertex v;
  if (to < from) {
    float step = -M_PI / 20.0;
    while (angle > to) {
      v = { center->x + (float)cos(angle) * radius, center->y + (float)sin(angle) * radius, center->z, 1 };
      transformVertex(&v);
      points.push_back(v);
      angle += step;
    }
  }
  else {
    float step = M_PI / 20.0;
    while (angle < to) {
      v = { center->x + (float)cos(angle) * radius, center->y + (float)sin(angle) * radius, center->z, 1 };
      transformVertex(&v);
      points.push_back(v);
      angle += step;
    }
  }
  v = { center->x + (float)cos(to) * radius, center->y + (float)sin(to) * radius, center->z, 1 };
  transformVertex(&v);
  points.push_back(v);
  transformVertex(center);
  points.push_back(*center);
  return _fillArea(&points);
}

Line _createLine(Vertex* v1, Vertex* v2, int* maxY, int* minY, std::set<int>* changeValues) {
  int y0 = v1->y, y1 = v2->y, y_max, y_min;
  changeValues->insert(y0);
  changeValues->insert(y1);
  float x;
  if (y0 > y1) {
    y_max = y0;
    y_min = y1;
    x = v2->x;
  }
  else {
    y_max = y1;
    y_min = y0;
    x = v1->x;
  }
  if (y_max > *maxY) {
    *maxY = y_max;
  }
  if (y_min < *minY) {
    *minY = y_min;
  }
  float deltaX = (v1->x - v2->x) / (v1->y - v2->y);
  return { y_min, y_max, x, deltaX, v1->z, v2->z, nullptr };
}

void Context::_fillArea(std::vector<Vertex>* points) {
  if (points->size() <= 1) return;

  // vector for pairs of points
  std::vector<Line> lines;
  const int last = points->size() - 1;
  int maxY = std::numeric_limits<int>::min(), minY = std::numeric_limits<int>::max(), y;
  std::set<int> changeValues;

  // fill lines container with values and sort them
  for (int i = 0; i < last; i++) {
    if ((int)points->at(i).y != (int)points->at(i + 1).y) {
      lines.push_back(_createLine(&points->at(i), &points->at(i + 1), &maxY, &minY, &changeValues));
    }
  }
  if ((int)points->at(0).y != (int)points->at(last).y) {
    lines.push_back(_createLine(&points->at(last), &points->at(0), &maxY, &minY, &changeValues));
  }
  std::sort(lines.begin(), lines.end(), compareLines);

  Line* head = nullptr;
  int linesCount = lines.size(), currentSize = 0, start, end;
  for (int i = 0; i < linesCount; i++) {
    if (lines[i].y_min > minY) {
      break;
    } else {
      lineInsert(&head, &lines[i]);
      currentSize++;
    }
  }

  y = minY;
  while (y < maxY) {
    Line* first = head;
    while(first != nullptr) {
      start = first->x;
      end = round(first->next->x);
      float z_param = 0, z_step = 1 / fabs((float)start - (float)end);
      for (int x = start; x < end; x++) {
        _drawPoint(x, y, _getValueForZBuffer(1 / first->z0, 1 / first->z1, z_param));
        z_param += z_step;
      }
      first->x += first->deltaX;
      first->next->x += first->next->deltaX;
      first = first->next->next;
    }
    y++;
    if (changeValues.find(y) != changeValues.end()) {
      Line* current = head, *t;
      while (current != nullptr) {
        t = current;
        current = current->next;
        t->next = nullptr;
      }
      head = nullptr;
      currentSize = 0;
      for (int i = 0; i < linesCount; i++) {
        if (lines[i].y_min <= y && lines[i].y_max > y) {
          lineInsert(&head, &lines[i]);
          currentSize++;
        }
      }
    }
    else lineSort(&head, currentSize);
  }
}


void Context::normalize(Vertex *v) {
  float size = sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
  if (size == 1.0)
    return;
  v->x /= size;
  v->y /= size;
  v->z /= size;
}

void Context::fromHomogeneous(Vertex *v) {
  if (v->w == 0 || v->w == 1)
    return;
  v->x /= v->w;
  v->y /= v->w;
  v->z /= v->w;
  v->w = 1;
}
