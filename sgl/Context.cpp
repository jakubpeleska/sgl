#define _USE_MATH_DEFINES

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>

#include "Context.h"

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
  transformChanged = true;
  _transformMatrix = new float[16];
  drawColor = { 0,0,0 };
  drawingMode = SGL_POINTS;
  areaMode = SGL_FILL;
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
  case SGL_POLYGON:
    switch (areaMode)
    {
      case SGL_POINT:
        _drawPoints();
        break;
      case SGL_LINE:
        _drawLineLoop();
        break;
      case SGL_FILL:
      default:
        break;
    }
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
    _draw8Points(x, y, _cx, _cy);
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
    _drawLine(last.x, last.y, v.x, v.y);
    last = v;
  }
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to) {
  if(fabs(from-to) >= 2*M_PI){
    drawEllipse(cx, cy, cz, radius, radius);
  }
  updateTransformMatrix();
  float angle = from;
  Vertex last = { cx + (float)cos(from) * radius, cy + (float)sin(from) * radius, cz, 1 }, v;
  transformVertex(_transformMatrix, &last);
  if(to < from) {
    float step = -M_PI / 20.0;
    while (angle > to) {
      angle += step;
      v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
      transformVertex(_transformMatrix, &v);
      _drawLine(last.x, last.y, v.x, v.y);
      last = v;
    }
  } else {
    float step = M_PI / 20.0;
    while (angle < to) {
      angle += step;
      v = { cx + (float)cos(angle) * radius, cy + (float)sin(angle) * radius, cz, 1 };
      transformVertex(_transformMatrix, &v);
      _drawLine(last.x, last.y, v.x, v.y);
      last = v;
    }
  }
  v = { cx + (float)cos(to) * radius, cy + (float)sin(to) * radius, cz, 1 };
  transformVertex(_transformMatrix, &v);
  _drawLine(last.x, last.y, v.x, v.y);
}

void Context::updateTransformMatrix() {
  if (!transformChanged) return;
  float temp[16];
  matrixMult(temp, _viewportMatrix, _transStacks[1].top());
  matrixMult(_transformMatrix, temp, _transStacks[0].top());
  transformChanged = false;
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

void Context::_drawTriangles() {
  for (int i = 0; i < VAO.size(); i+=3) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
    _drawLine(VAO[i + 1].x, VAO[i + 1].y, VAO[i + 2].x, VAO[i + 2].y);
    _drawLine(VAO[i + 2].x, VAO[i + 2].y, VAO[i].x, VAO[i].y);
  }
}

bool _compareLines(Line left, Line right) {
  return left.y_min == right.y_min ? left.y_max < right.y_max : left.y_min > right.y_min;
}

void _lineInsert(Line** headRef, Line* insert)
{
  Line* current;
  if (*headRef == nullptr || (*headRef)->x >= insert->x) {
    insert->next = *headRef;
    *headRef = insert;
  } else {
    current = *headRef;
    while (current->next != nullptr && current->next->x < insert->x) {
      current = current->next;
    }
    insert->next = current->next;
    current->next = insert;
  }
}

void _lineRemove(Line** headRef, Line* remove)
{
  Line* current;
  if (*headRef == nullptr) {
    return;
  } else if (*headRef == remove) {
    *headRef = (*headRef)->next;
  } else {
    current = *headRef;
    while (current->next != nullptr || current->next != remove) {
      current = current->next;
    }
    current->next = remove->next;
    remove->next = nullptr;
  }
}


void swap(int* xp, int* yp)
{
  int temp = *xp;
  *xp = *yp;
  *yp = temp;
}

void _lineSort(Line** headRef, int n)
{
  if (*headRef == nullptr || n <= 0) return;
  int i, j;
  Line* current;
  for (i = 0; i < n - 1; i++) {
    current = *headRef;
    for (j = 0; j < n - i - 1; j++) {
      if (arr[j] > arr[j + 1])
        swap(&arr[j], &arr[j + 1]);
    }
  }
}

void Context::_fillArea() {
  if (VAO.size() <= 1) return;
  std::vector<Line> lines;
  const int last = VAO.size() - 1;
  int maxY = -1, minY = height, y;
  for (int i = 0; i < last; i++) {
    int y0 = VAO[i].y, y1 = VAO[i + 1].y, y_max, y_min;
    float x;
    if (y0 == y1) {
      continue;
    } else if (y0 > y1) {
      y_max = y0;
      y_min = y1;
      x = VAO[i + 1].x;
    } else {
      y_max = y1;
      y_min = y0;
      x = VAO[i].x;
    }
    if (y_max > maxY) {
      maxY = y_max;
    }
    if (y_min < minY) {
      minY = y_min;
    }
    float deltaX = (VAO[i].x - VAO[i + 1].x) / (VAO[i].y - VAO[i + 1].y);
    lines.push_back({ y_min, y_max, x, deltaX, nullptr });
  }
  std::sort(lines.begin(), lines.end(), _compareLines);
  int linesCount = lines.size();
  int start = 0, end = end;
  for (int i = 0; i < linesCount; i++) {
    if (minY < lines[i].y_min) {
      end = i;
    }
  }
  Line* head = nullptr;
  for (int i = 0; i < end; i++) {
    _sortedInsert(&head, &lines[i]);
  }
  y = minY;
  while (y < maxY) {
    Line* first = head;
    while(first != nullptr) {
      int limit = first->next->x;
      for (int x = first->x; x < limit; x++) {
        _drawPoint(x, y);
      }
      first->x -= first->deltaX;
      first->next->x -= first->next->deltaX;
      first = first->next->next;
    }
    y++;
    for (int i = start; i < linesCount; i++) {
      if (y < lines[i].y_max) {
        start = i;
        break;
      }
      else {
        _sortedRemove(&head, &lines[i]);
      }
    }
    for (int i = end; i < linesCount; i++) {
      if (y < lines[i].y_min) {
        end = i;
        break;
      }
      else {
        _sortedInsert(&head, &lines[i]);
      }
    }
  }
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

void Context::fromHomogeneous(Vertex &v) {
  if (v.w == 1 || v.w == 0)
    return;
  v.x /= v.w;
  v.y /= v.w;
  v.z /= v.w;
  v.w = 1;
}
