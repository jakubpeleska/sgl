#pragma once
#define _USE_MATH_DEFINES

#include <cmath>
#include <stack>
#include <vector>

#include "sgl.h"
#include "utils.h"

class Context {
public:
  // Init parameters
  int id;
  int width;
  int height;

  // Drawing buffers
  float *colorBuffer;
  float *depthBuffer;

  // Drawing properties
  Color clearColor;
  Color drawColor;
  int pointSize;
  bool isDrawing;
  sglEElementType drawingMode;
  std::vector<Vertex> VAO;

  // Transformation properties
  sglEMatrixMode matrixMode;
  float *currentMatrix;
  void updateTransformMatrix();
  std::stack<float *> *getCurrentStack();
  void setViewportTransform(int x, int y, int width, int height);

  // Methods
  Context(int id, int width, int height);
  void draw();
  void drawCircle(float cx, float cy, float cz, float radius);
  void drawEllipse(float cx, float cy, float cz, float a, float b);
  void drawArc(float cx, float cy, float cz, float radius, float from,
               float to);
  ~Context();

private:
  Viewport _viewport;
  int _bufferSize;
  std::stack<float *> _transStacks[2];
  float *_viewportMatrix;
  float *_transformMatrix;
  void _transformVAO();
  void _drawPoint(int x, int y);
  void _drawLine(int x0, int y0, int x1, int y1);
  void _drawPoints();
  void _drawLines();
  void _drawLineStrip();
  void _drawLineLoop();
  void _draw4Points(int x, int y, float cx, float cy, float cz);
  void _draw8Points(int x, int y, int cx, int cy);
  void fromHommogenous(Vertex &v);
  void normalize(Vertex &v);
};