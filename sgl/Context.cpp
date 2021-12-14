#define _USE_MATH_DEFINES
#define GET_DEPTH_VALUE(z0, z1, t) 1 / (z0 + t * (z1 - z0))

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <limits>
#include <iostream>

#include "Context.h"
#include "Light.h"

Context::Context(int id, int width, int height) {
  this->id = id;
  this->width = width;
  this->height = height;
  _bufferSize = width * height;
  colorBuffer = new float[(int)(3 * width * height)];
  clearColor = { 0, 0, 0 };
  depthBuffer = new float[(int)(width * height)];
  matrixMode = SGL_MODELVIEW;
  isDrawing = false;
  pointSize = 1;
  emissiveCnt = 0;
  _viewport = { 0, 0, width / 2, height / 2 };
  _transStacks[SGL_MODELVIEW].push(new float[16]);
  _transStacks[SGL_PROJECTION].push(new float[16]);
  currentMatrix = _transStacks[matrixMode].top();
  _viewportMatrix = new float[16];
  transformChanged = true;
  _transformMatrix = new float[16];
  _fullTransformMatrix = new float[16];
  drawColor = { 0,0,0 };
  drawingMode = SGL_POINTS;
  areaMode = SGL_FILL;
  depthEnabled = true;
  currentMaterial = nullptr;
  sceneOpened = false;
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

  vec4 center = { cx, cy, cz, 1 };
  transformVertex(&center);

  if (areaMode == SGL_POINT) {
    return _drawCenter(center);
  }
  radius *=
    (float)sqrt((double)_fullTransformMatrix[0] * (double)_fullTransformMatrix[5] -
      (double)_fullTransformMatrix[1] * (double)_fullTransformMatrix[4]);
  if (areaMode == SGL_LINE) {
    _drawCircleBorder(center, radius);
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
    vec4 center = { cx,cy,cz, 1 };
    transformVertex(&center);
    return _drawCenter(center);
  }
  float step = 2 * M_PI / 40;
  vec4 last = { cx + 1 * a, cy, cz, 1 };
  transformVertex(&last);
  if (areaMode == SGL_LINE) {
    for (int i = 1; i <= 40; i++) {
      float angle = step * i;
      vec4 v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
      transformVertex(&v);
      _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
      last = v;
    }
  }
  else {
    std::vector<vec4> points;
    points.push_back(last);
    for (int i = 1; i < 40; i++) {
      float angle = step * i;
      vec4 v = { cx + (float)cos(angle) * a, cy + (float)sin(angle) * b, cz, 1 };
      transformVertex(&v);
      points.push_back(v);
    }
    _fillArea(points);
  }
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to) {
  if(std::fabs(from-to) >= 2*M_PI){
    drawEllipse(cx, cy, cz, radius, radius);
  }
  updateTransformMatrix(false);
  vec4 center = { cx,cy,cz, 1 };
  switch(areaMode) {
    case SGL_POINT:
      transformVertex(&center);
      return _drawCenter(center);
    case SGL_LINE: 
      return _drawArcBorder(center, radius, from, to);
    case SGL_FILL:
    default:
      return _drawArcFill(center, radius, from, to);
  }
}

void Context::updateTransformMatrix(bool fromCircle) {
  if (!transformChanged) return;
  matrixMult(_transformMatrix, _transStacks[SGL_PROJECTION].top(), _transStacks[SGL_MODELVIEW].top());
  if(fromCircle)
    matrixMult(_fullTransformMatrix, _viewportMatrix, _transformMatrix);
  transformChanged = false;
}

void Context::transformVertex(vec4* v) {
  multVertex(_transformMatrix, *v);
  fromHomogeneous(v);
  multVertex(_viewportMatrix, *v);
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

void Context::clearScene()
{
  for (auto prim : scenePrimitives)
    delete(prim);
  scenePrimitives.clear();
  for (auto mat : materials)
    delete(mat);
  materials.clear();
  for (auto l : lights)
    delete(l);
  lights.clear();
}

void Context::rayTrace()
{
  float invCamera[16], invVPW[16];
  updateTransformMatrix(true);
  memcpy(invVPW, _fullTransformMatrix, sizeof(float) * 16);
  memcpy(invCamera, _transStacks[SGL_MODELVIEW].top(), sizeof(float) * 16);
  if (!inverse(invCamera) && !inverse(invVPW)) {
    vec4 camPos = vec4(0,0,0,1);
    multVertex(invCamera, camPos);
    for (int y = 0; y < height; y++) {
      for (int x = 0; x < width; x++) {
        vec4 point = vec4((float)x, (float)y, -1, 1);
        multVertex(invVPW, point);
        point = point / point.w;
        Ray r = { camPos, camPos - point };
        normalize(&r.direction);
        HitInfo h;
        ScenePrimitive* p = nullptr;
        for (unsigned int i = 0; i < scenePrimitives.size(); i++) {
          //// Backface culling - temporary!
          if (dynamic_cast<Triangle*>(scenePrimitives[i]) != nullptr) {
            if (dot(scenePrimitives[i]->GetNormal(r.origin), r.direction) > 0.0) {
              continue;
            }
          }
          if (scenePrimitives[i]->FindIntersection(r, h)) {
            p = scenePrimitives[i];
          }
        }
        
        if (p != nullptr) {
            vec3 color = vec3();
            if (dynamic_cast<EmissiveMaterial*>(p->material) != nullptr) {
                color = p->material->color;
            }
            else{
              vec3 cam = vec3(camPos);
              h.position = r.origin + r.direction * h.t;
              h.normal = p->GetNormal(h.position);
              for (unsigned int i = 0; i < lights.size(); i++) {
                if (dynamic_cast<PointLight*>(lights[i]) != nullptr) {
                  PointLight& l = *((PointLight*)lights[i]);
                  if (_isLightVisible(l.position, h.position)) {
                    color = color + _lightColor(l, l.position, *p->material, h.position, h.normal, cam);
                  }
                  continue;
                }
                if (dynamic_cast<AreaLight*>(lights[i]) != nullptr) {
                    AreaLight& l = *((AreaLight*)lights[i]);
                    for (int i = 0; i < LIGHT_SAMPLES_COUNT; i += 1) {
                        vec3 pos = l.Sample();
                        if (_isLightVisible(pos, h.position)) {
                            color = color + _lightColor(l, pos, *p->material, h.position, h.normal, cam);
                        }
                    }
                }
              }
          
          
          
              if (p->material->ks != 0) {
                Ray refl = { h.position, reflect(h.normal, r.direction) };
                color += _rayTraceRecursive(0, refl) * p->material->ks;
              }

              if (p->material->tr != 0) {
                Ray refr = { h.position, refract(h.normal, r.direction, p->material->ior) };
                color += _rayTraceRecursive(0, refr) * p->material->tr;
              }
          }
          unsigned index = (y * width + x);
          unsigned colorIndex = index * 3;
          colorBuffer[colorIndex] = color.x;
          colorBuffer[colorIndex + 1] = color.y;
          colorBuffer[colorIndex + 2] = color.z;
          if (depthEnabled) {
            depthBuffer[index] = h.t / length(r.direction);
          }
        }
        else {
          unsigned index = (y * width + x);
          unsigned colorIndex = index * 3;
          vec3 color = _envColorFromDirection(r.direction);
          colorBuffer[colorIndex] = color.x;
          colorBuffer[colorIndex + 1] = color.y;
          colorBuffer[colorIndex + 2] = color.z;
        }
      }
    }
  }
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
  while (!_transStacks[SGL_MODELVIEW].empty()) {
    delete[] _transStacks[SGL_MODELVIEW].top();
    _transStacks[SGL_MODELVIEW].pop();
  }
  while (!_transStacks[SGL_PROJECTION].empty()) {
    delete[] _transStacks[SGL_PROJECTION].top();
    _transStacks[SGL_PROJECTION].pop();
  }
  clearScene();
}

void Context::_transformVAO() {
  // Parallelization and vector operations possible here
  for (size_t i = 0; i < VAO.size(); i++)
    transformVertex(&VAO[i]);
}

void Context::_drawPoint(int x, int y, float z) {
    if (x < 0 || y < 0 || y >= height || x >= width) return;
    const int index = width * y + x;
    if (depthEnabled) {
      z = 1 / z;
      if (depthBuffer[index] < z)
          return;
      depthBuffer[index] = z;
    }
    memcpy(colorBuffer + (index * 3), &drawColor, 12);
}

void Context::_drawLine(int x0, int y0, float z0, int x1, int y1, float z1) {
    int deltaX = std::abs(x1 - x0) * 2, deltaY = std::abs(y1 - y0) * 2;
    int signX = x0 < x1 ? 1 : -1, signY = y0 < y1 ? 1 : -1;

    int x = x0, y = y0;
    float z0_inv = 1 / z0, z1_inv = 1 / z1, z_param = 0, z_step;

    if (deltaX < deltaY) {
        int p = deltaX - std::abs(y1 - y0);
        z_step = 1 / std::fabs((float)y0 - (float)y1);
        while (y != y1) {
            _drawPoint(x, y, GET_DEPTH_VALUE(z0_inv, z1_inv, z_param));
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
        int p = deltaY - std::abs(x1 - x0);
        z_step = 1 / std::fabs((float)x0 - (float)x1);
        while (x != x1) {
            _drawPoint(x, y, GET_DEPTH_VALUE(z0_inv, z1_inv, z_param));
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

void Context::_drawCenter(vec4& center) {
  int cx = center.x, cy = center.y, cz = center.z;
  if (pointSize == 1) {
    _drawPoint(cx, cy, cz);
  }
  else {
    int offset = pointSize / 2;
    for (int x = 0; x < pointSize; x++) {
      for (int y = 0; y < pointSize; y++) {
        _drawPoint(cx + x - offset, cy + y - offset, cz);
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
        _fillArea(VAO);
        break;
    }
}

void Context::_draw8Points(int x, int y, vec4& center) 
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

vec3 Context::_lightColor(Light& l, vec3& lPos, Material& m, vec3& point, vec3& norm, vec3& cam)
{
  vec3 L = lPos - point;
  float dist = length(L);
  normalize(&L);
  vec3 R = reflect(norm, vec3() - L);
  normalize(&R);
  vec3 V = cam - point;
  normalize(&V);
  float cosAlpha = std::max((float)0, dot(norm, L));
  float cosBeta = std::max((float)0, dot(R, V));
  
  vec3 diffuse = m.diffuse * (l.color * cosAlpha);
  vec3 specular = m.specular * (l.color * pow(cosBeta, m.shininess));
  return (diffuse + specular) * l.getIntensity(dist, L);
}

bool Context::_isLightVisible(vec3& lPos, vec3& i) {
  Ray r = { i, lPos - i};
  HitInfo h;
  for (unsigned int i = 0; i < scenePrimitives.size(); i++) {
    if (scenePrimitives[i]->FindIntersection(r, h) && h.t < LIGHT_ERROR) {
      return false;
    }
  }
  return true;
}

void Context::_drawTriangles() {
  for (size_t i = 0; i < VAO.size(); i+=3) {
    _drawLine(VAO[i].x, VAO[i].y, VAO[i].z, VAO[i + 1].x, VAO[i + 1].y, VAO[i+1].z);
    _drawLine(VAO[i + 1].x, VAO[i + 1].y, VAO[i + 1].z, VAO[i + 2].x, VAO[i + 2].y, VAO[i + 2].z);
    _drawLine(VAO[i + 2].x, VAO[i + 2].y, VAO[i + 2].z, VAO[i].x, VAO[i].y, VAO[i].z);
  }
  if (areaMode == SGL_FILL) {
      std::vector<vec4> points;
      for (size_t i = 0; i < VAO.size(); i += 3) {
          points.push_back(VAO[i]);
          points.push_back(VAO[i + 1]);
          points.push_back(VAO[i + 2]);
          _fillArea(points);
          points.clear();
      }
  }
}

void _fillTriangleArea(std::vector<vec4>& points)
{
    // optimization of _fillArea
    // TODO
}

void Context::_drawCircleBorder(vec4& center, int r)
{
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

void Context::_drawArcBorder(vec4& center, float radius, float from, float to)
{
  float angle = from;
  vec4 last = { center.x + (float)cos(from) * radius, center.y + (float)sin(from) * radius, center.z, 1 }, v;
  transformVertex(&last);
  if (to < from) {
    float step = -M_PI / 20.0;
    angle += step;
    while (angle > to) {
      v = { center.x + (float)cos(angle) * radius, center.y + (float)sin(angle) * radius, center.z, 1 };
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
      v = { center.x + (float)cos(angle) * radius, center.y + (float)sin(angle) * radius, center.z, 1 };
      transformVertex(&v);
      _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
      angle += step;
      last = v;
    }
  }
  v = { center.x + (float)cos(to) * radius, center.y + (float)sin(to) * radius, center.z, 1 };
  transformVertex(&v);
  _drawLine(last.x, last.y, last.z, v.x, v.y, v.z);
}

void Context::_drawArcFill(vec4& center, float radius, float from, float to)
{
  std::vector<vec4> points;
  float angle = from;
  vec4 v;
  if (to < from) {
    float step = -M_PI / 20.0;
    while (angle > to) {
      v = { center.x + (float)cos(angle) * radius, center.y + (float)sin(angle) * radius, center.z, 1 };
      transformVertex(&v);
      points.push_back(v);
      angle += step;
    }
  }
  else {
    float step = M_PI / 20.0;
    while (angle < to) {
      v = { center.x + (float)cos(angle) * radius, center.y + (float)sin(angle) * radius, center.z, 1 };
      transformVertex(&v);
      points.push_back(v);
      angle += step;
    }
  }
  v = { center.x + (float)cos(to) * radius, center.y + (float)sin(to) * radius, center.z, 1 };
  transformVertex(&v);
  points.push_back(v);
  transformVertex(&center);
  points.push_back(center);
  return _fillArea(points);
}

Line _createLine(vec4& v1, vec4& v2, int& maxY, int& minY) {
  int y_max, y_min;
  float x, z;
  if (v1.y > v2.y) {
    y_max = v1.y;
    y_min = v2.y;
    x = v2.x;
    z = v2.z;
  }
  else {
    y_max = v2.y;
    y_min = v1.y;
    x = v1.x;
    z = v1.z;
  }
  if (y_max > maxY) {
    maxY = y_max;
  }
  if (y_min < minY) {
    minY = y_min;
  }
  return { y_min, y_max, x, (v1.x - v2.x) / (v1.y - v2.y), z, (v1.z - v2.z) / (v1.y - v2.y), nullptr };
}

void Context::_fillArea(std::vector<vec4>& points) {
  if (points.size() <= 1) return;

  // vector for pairs of points
  std::vector<Line> lines;
  const int last = points.size() - 1;
  int maxY = std::numeric_limits<int>::min(), minY = std::numeric_limits<int>::max(), y;
  std::set<int> changeValues;

  // fill lines container with values and sort them
  for (int i = 0; i < last; i++) {
    if ((int)points[i].y != (int)points[i + 1].y) {
      lines.push_back(_createLine(points[i], points[i + 1], maxY, minY));
      changeValues.insert(points[i].y);
      changeValues.insert(points[i + 1].y);
    }
  }
  if ((int)points[0].y != (int)points[last].y) {
    lines.push_back(_createLine(points[last], points[0], maxY, minY));
    changeValues.insert(points[0].y);
    changeValues.insert(points[last].y);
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
      float z_param = 0,
            z_step = 1 / ((float)end - (float)start),
            z0 = 1 / first->z,
            z1 = 1 / first->next->z;

      for (int x = start; x < end; x++) {
        _drawPoint(x, y, GET_DEPTH_VALUE(z0, z1, z_param));
        z_param += z_step;
      }
      first->x += first->deltaX;
      first->next->x += first->next->deltaX;

      first->z += first->deltaZ;
      first->next->z += first->next->deltaZ;
      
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

vec3 Context::_rayTraceRecursive(char depth, Ray& ray)
{
  normalize(&ray.direction);
  ScenePrimitive* p = nullptr;
  HitInfo h;
  // find the closest primitive that intersects the ray
  for (unsigned int i = 0; i < scenePrimitives.size(); i++) {
    if (scenePrimitives[i]->FindIntersection(ray, h)) {
      p = scenePrimitives[i];
    }
  }
  if (p != nullptr) {
    vec3 position = ray.origin + ray.direction * h.t;
    vec3 normal = p->GetNormal(position);

    vec3 ret = { 0,0,0 };
    for (Light* light : lights) {
      if (dynamic_cast<PointLight*>(light) != nullptr) {
        if (_isLightVisible(((PointLight*)light)->position, position)) {
          ret += _lightColor(*((PointLight*)light), ((PointLight*)light)->position, *p->material, position, normal, ray.origin);
        }
      }
      if (dynamic_cast<AreaLight*>(light) != nullptr) {
          AreaLight& l = *((AreaLight*)light);
          for (int i = 0; i < LIGHT_SAMPLES_COUNT; i += 1) {
              vec3 pos = l.Sample();
              if (_isLightVisible(pos, h.position)) {
                  ret += _lightColor(l, pos, *p->material, position, normal, ray.origin);
              }
          }
      }
    }

    if (depth < MAX_RAY_RECURSION_DEPTH) {
      //vec3 colorRefl = { 0,0,0 };
      //vec3 colorRefr = { 0,0,0 };
      if (p->material->ks != 0) {
        Ray r = { position, reflect(normal, ray.direction) };
        ret += _rayTraceRecursive(depth + 1, r) * p->material->ks;
      }
      if (p->material->tr != 0) {
        Ray r = { position, refract(normal, ray.direction, p->material->ior) };
        ret += _rayTraceRecursive(depth + 1, r) * p->material->tr;
      }
      //ret += colorRefl * p->material->ks + colorRefr * p->material->tr;
    }
    return ret;
  }
  return _envColorFromDirection(ray.direction);
}

vec3 Context::_envColorFromDirection(vec3& normDir)
{
  if (!envSet) return vec3();
  vec2 uv = directionToUV(normDir);
  int y = uv.y * (float)envHeight;
  int x = uv.x * (float)envWidth;
  int index = (y * envWidth + x) * 3;
  return vec3(envMap[index],  envMap[index + 1] , envMap[index + 2]);
}
