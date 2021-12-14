//---------------------------------------------------------------------------
// sgl.cpp
// Empty implementation of the SGL (Simple Graphics Library)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------
#include <cfloat>
#include <cstring>
#include <iostream>
#include <cmath>

#include "sgl.h"
#include "ContextManager.h"
#include "ScenePrimitive.h"
#include "utils.h"

//---------------------------------------------------------------------------
// Global variables
//---------------------------------------------------------------------------

ContextManager* _contextManager = nullptr;

/// Current error code.
static sglEErrorCode _libStatus = SGL_NO_ERROR;

static inline void setErrCode(sglEErrorCode c) {
  if (_libStatus == SGL_NO_ERROR)
    _libStatus = c;
}

//---------------------------------------------------------------------------
// sglGetError()
//---------------------------------------------------------------------------
sglEErrorCode sglGetError(void) {
  sglEErrorCode ret = _libStatus;
  _libStatus = SGL_NO_ERROR;
  return ret;
}

//---------------------------------------------------------------------------
// sglGetErrorString()
//---------------------------------------------------------------------------
const char *sglGetErrorString(sglEErrorCode error) {
  static const char *errStrigTable[] = {
      "Operation succeeded",
      "Invalid argument(s) to a call",
      "Invalid enumeration argument(s) to a call",
      "Invalid call",
      "Quota of internal resources exceeded",
      "Internal library error",
      "Matrix stack overflow",
      "Matrix stack underflow",
      "Insufficient memory to finish the requested operation"};

  if ((int)error < (int)SGL_NO_ERROR || (int)error > (int)SGL_OUT_OF_MEMORY)
    return "Invalid value passed to sglGetErrorString()";

  return errStrigTable[(int)error];
}

//---------------------------------------------------------------------------
// Initialization functions
//---------------------------------------------------------------------------

void sglInit(void) { _contextManager = new ContextManager(); }

void sglFinish(void) {
  delete _contextManager;
  _contextManager = NULL;
}

int sglCreateContext(int width, int height) {
  int id = _contextManager->createContext(width, height);
  if (id < 0) {
    setErrCode(SGL_OUT_OF_MEMORY);
  }
  return id;
}

void sglDestroyContext(int id) {
  if (id == _contextManager->currentContext->id) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  try {
    Context *toBeDeleted = _contextManager->contexts.at(id);
    delete toBeDeleted;
    _contextManager->contexts.erase(id);
  } catch (std::out_of_range &e) {
    setErrCode(SGL_INVALID_VALUE);
  }
}

void sglSetContext(int id) {
  try {
    Context *c = _contextManager->contexts.at(id);
    _contextManager->currentContext = c;
  } catch (std::out_of_range &e) {
    setErrCode(SGL_INVALID_VALUE);
  }
}

int sglGetContext(void) {
  if (_contextManager->currentContext == nullptr) {
    setErrCode(SGL_INVALID_OPERATION);
    return -1;
  }
  return _contextManager->currentContext->id;
}

float *sglGetColorBufferPointer(void) {
  if (_contextManager->currentContext == nullptr) {
    return NULL;
  }
  return _contextManager->currentContext->colorBuffer;
}

bool sglIsValidOperation() {
  return _contextManager->currentContext != nullptr && !_contextManager->currentContext->isDrawing;
}

//---------------------------------------------------------------------------
// Drawing functions
//---------------------------------------------------------------------------

void sglClearColor(float r, float g, float b, float alpha) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->clearColor = {r, g, b };
}

void sglClear(unsigned what) {
  if (what >> 2) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  Context *c = _contextManager->currentContext;
  int size = c->width * c->height;
  if (what & SGL_COLOR_BUFFER_BIT) {
    /// ???????????????????????
    ///  Maybe there is a better way to do this?
    /// ???????????????????????
    for (int i = 0; i < size; i++) {
      c->colorBuffer[i * 3] = c->clearColor.r;
      c->colorBuffer[i * 3 + 1] = c->clearColor.g;
      c->colorBuffer[i * 3 + 2] = c->clearColor.b;
    }
  }
  if (what & SGL_DEPTH_BUFFER_BIT) {
    std::fill(c->depthBuffer, c->depthBuffer + (size - 1), 1);
  }
}

void sglBegin(sglEElementType mode) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (mode >= 0 && mode < 8) {
    _contextManager->currentContext->drawingMode = mode;
    _contextManager->currentContext->isDrawing = true;
  } else if (mode == 8) {
    _contextManager->currentContext->isDrawing = true;
  } else {
    setErrCode(SGL_INVALID_ENUM);
  }
}

void sglEnd(void) {
  Context *c = _contextManager->currentContext;
  if (c == nullptr || !c->isDrawing) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (c->sceneOpened && c->drawingMode == SGL_POLYGON) {
    auto VAO = c->VAO;
    for (size_t i = 0; i < c->VAO.size(); i += 3) {
        std::cout << typeid(*c->currentMaterial).name() << std::endl;
      c->scenePrimitives.push_back(new Triangle(c->VAO[i], c->VAO[i + 1], c->VAO[i + 2], c->currentMaterial));
      if (dynamic_cast<EmissiveMaterial*>(c->currentMaterial) != nullptr) {
          c->lights.push_back(new AreaLight((Triangle*)c->scenePrimitives.back()));
      }
    }
    c->VAO.clear();
  }
  else {
    c->draw();
  }
  c->isDrawing = false;
}

void sglVertex4f(float x, float y, float z, float w) {
  _contextManager->currentContext->VAO.push_back({x, y, z, w});
}

void sglVertex3f(float x, float y, float z) {
  _contextManager->currentContext->VAO.push_back({x, y, z, 1});
}

void sglVertex2f(float x, float y) {
  _contextManager->currentContext->VAO.push_back({x, y, 0, 1});
}

void sglCircle(float x, float y, float z, float radius) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (radius <= 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  _contextManager->currentContext->drawCircle(x, y, z, radius);
}

void sglEllipse(float x, float y, float z, float a, float b) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (a <= 0 || b <= 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  _contextManager->currentContext->drawEllipse(x, y, z, a, b);
}

void sglArc(float x, float y, float z, float radius, float from, float to) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (radius <= 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  _contextManager->currentContext->drawArc(x, y, z, radius, from, to);
}

//---------------------------------------------------------------------------
// Transform functions
//---------------------------------------------------------------------------

void sglMatrixMode(sglEMatrixMode mode) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (mode != SGL_MODELVIEW && mode != SGL_PROJECTION) {
    setErrCode(SGL_INVALID_ENUM);
    return;
  }

  _contextManager->currentContext->matrixMode = mode;
  _contextManager->currentContext->currentMatrix =
      _contextManager->currentContext->getCurrentStack()->top();
}

void sglPushMatrix(void) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  float* duplicate = new float[16];
  memcpy(duplicate, _contextManager->currentContext->currentMatrix,
    16 * sizeof(float));
  std::stack<float*>* s = _contextManager->currentContext->getCurrentStack();
  s->push(duplicate);
  _contextManager->currentContext->currentMatrix = s->top();
}

void sglPopMatrix(void) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }

  std::stack<float*>* s = _contextManager->currentContext->getCurrentStack();
  if (s->size() <= 1) {
    setErrCode(SGL_STACK_UNDERFLOW);
    return;
  }
  delete[] s->top();
  s->pop();
  _contextManager->currentContext->currentMatrix = s->top();
}

void sglLoadIdentity(void) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }

  loadIdentity(_contextManager->currentContext->currentMatrix);
}

void sglLoadMatrix(const float *matrix) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;
  memcpy(_contextManager->currentContext->currentMatrix, matrix, 16 * sizeof(float));
}

void sglMultMatrix(const float *matrix) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;
  float newMatrix [16];
  matrixMult(newMatrix, _contextManager->currentContext->currentMatrix, matrix);

  sglLoadMatrix(newMatrix);
}

void sglTranslate(float x, float y, float z) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;
  vec4 v = { x, y, z, 0 };
  matrixTranslate(_contextManager->currentContext->currentMatrix, v);
}

void sglScale(float scalex, float scaley, float scalez) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;
  vec4 v = { scalex, scaley, scalez, 1 };
  matrixScale(_contextManager->currentContext->currentMatrix, &v);
}

void sglRotate2D(float angle, float centerx, float centery) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  float matrix[16];
  float cosAlpha = cos(angle);
  float sinAlpha = sin(angle);

  matrix[0] = matrix[5] = cosAlpha;
  matrix[1] = sinAlpha;
  matrix[4] = -sinAlpha;
  matrix[12] = -centerx * cosAlpha + centery * sinAlpha + centerx;
  matrix[13] = -centerx * sinAlpha - centery * cosAlpha + centery;
  matrix[10] = matrix[15] = 1;
  matrix[2] = matrix[3] = matrix[6] = matrix[7] = matrix[8] = matrix[9] =
      matrix[11] = matrix[14] = 0;

  sglMultMatrix(matrix);
}

void sglRotateY(float angle) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;

  float matrix[16];
  float cosAlpha = cos(angle);
  float sinAlpha = sin(angle);

  matrix[0] = matrix[10] = cosAlpha;
  matrix[2] = sinAlpha;
  matrix[8] = -sinAlpha;
  matrix[5] = matrix[15] = 1;
  matrix[1] = matrix[3] = matrix[4] = matrix[6] = matrix[7] = matrix[9] =
    matrix[11] = matrix[12] = matrix[13] = matrix[14] = 0;

  sglMultMatrix(matrix);
}

void sglOrtho(float left, float right, float bottom, float top, float near,
              float far) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;

  float fmn = (far - near), tmb = (top - bottom), rml = (right - left);

  float matrix[16];
  matrix[0] = 2 / rml;
  matrix[5] = 2 / tmb;
  matrix[10] = -2 / fmn;
  matrix[12] = -(right + left) / rml;
  matrix[13] = -(top + bottom) / tmb;
  matrix[14] = -(far + near) / fmn;
  matrix[15] = 1;
  matrix[1] = matrix[2] = matrix[3] = matrix[4] = matrix[6] = matrix[7] =
      matrix[8] = matrix[9] = matrix[11] = 0;

  sglMultMatrix(matrix);
}

void sglFrustum(float left, float right, float bottom, float top, float near,
                float far) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->transformChanged = true;

  float matrix[16];
  matrix[0] = 2 * near / (right - left);
  matrix[5] = 2 * near / (top - bottom);
  matrix[10] = -(far + near) / (far - near);
  matrix[8] = (right + left) / (right - left);
  matrix[9] = (top + bottom) / (top - bottom);
  matrix[11] = -1;
  matrix[14] = 2 * far * near / (far - near);
  matrix[1] = matrix[2] = matrix[3] = matrix[4] = matrix[6] = matrix[7] =
      matrix[12] = matrix[13] = matrix[15] = 0;

  sglMultMatrix(matrix);
}

void sglViewport(int x, int y, int width, int height) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (width <= 0 || height <= 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  _contextManager->currentContext->transformChanged = true;
  _contextManager->currentContext->setViewportTransform(x, y, width, height);
}

//---------------------------------------------------------------------------
// Attribute functions
//---------------------------------------------------------------------------

void sglColor3f(float r, float g, float b) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->drawColor = {r, g, b };
}

void sglAreaMode(sglEAreaMode mode) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (mode >= 0 && mode < 3) {
    _contextManager->currentContext->areaMode = mode;
  } else {
    setErrCode(SGL_INVALID_ENUM);
  }
}

void sglPointSize(float size) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (size <= 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }

  _contextManager->currentContext->pointSize = size;
}

void sglEnable(sglEEnableFlags cap) {
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    if (cap & SGL_DEPTH_TEST)
        _contextManager->currentContext->depthEnabled = true;
    else
        setErrCode(SGL_INVALID_ENUM);
}

void sglDisable(sglEEnableFlags cap) {
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    if (cap & SGL_DEPTH_TEST)
        _contextManager->currentContext->depthEnabled = false;
    else
        setErrCode(SGL_INVALID_ENUM);
}

//---------------------------------------------------------------------------
// RayTracing oriented functions
//---------------------------------------------------------------------------

void sglBeginScene() 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    _contextManager->currentContext->clearScene();
    _contextManager->currentContext->sceneOpened = true;
}

void sglEndScene() 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    _contextManager->currentContext->sceneOpened = false;
}

void sglSphere(const float x, const float y, const float z,const float radius)
{
  auto context = _contextManager->currentContext;
  if (!sglIsValidOperation() || !context->sceneOpened) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  context->scenePrimitives.push_back(new Sphere(x, y, z, radius, context->currentMaterial));
}

void sglMaterial(const float r, const float g, const float b, const float kd,
                 const float ks, const float shine, const float T,
                 const float ior)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    _contextManager->currentContext->materials.push_back(new Material(vec3(r, g, b), kd, ks, shine, T, ior));
    _contextManager->currentContext->currentMaterial = _contextManager->currentContext->materials.back();
}

void sglPointLight(const float x, const float y, const float z, const float r,
                   const float g, const float b) 
{
  auto context = _contextManager->currentContext;
  if (!sglIsValidOperation() || !context->sceneOpened) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  _contextManager->currentContext->lights.push_back(new PointLight(x, y, z, r, g, b));
}

void sglRayTraceScene() 
{
  auto context = _contextManager->currentContext;
  if (!sglIsValidOperation() || context->sceneOpened) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  context->rayTrace();
}

void sglRasterizeScene() 
{
  auto context = _contextManager->currentContext;
  if (!sglIsValidOperation() || context->sceneOpened) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
}

void sglEnvironmentMap(const int width, const int height, float *texels) 
{
  if (!sglIsValidOperation()) {
      setErrCode(SGL_INVALID_OPERATION);
      return;
  }
  auto context = _contextManager->currentContext;
  context->envSet = true;
  context->envHeight = height;
  context->envWidth = width;
  context->envMap = texels;
}

void sglEmissiveMaterial(const float r, const float g, const float b,
                         const float c0, const float c1, const float c2) 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    std::cout << _contextManager->currentContext->materials.size() << std::endl;
    _contextManager->currentContext -> materials.push_back(new EmissiveMaterial(vec3(r, g, b), vec3(c0,c1,c2)));
    _contextManager->currentContext -> currentMaterial = _contextManager->currentContext->materials.back();
    _contextManager->currentContext -> emissiveCnt += 1;
}
