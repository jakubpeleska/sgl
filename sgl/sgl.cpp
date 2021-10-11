//---------------------------------------------------------------------------
// sgl.cpp
// Empty implementation of the SGL (Simple Graphics Library)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------

#include "sgl.h"

//---------------------------------------------------------------------------
// Global variables
//---------------------------------------------------------------------------

ContextManager* _contextManager = NULL;

/// Current error code.
static sglEErrorCode _libStatus = SGL_NO_ERROR;

static inline void setErrCode(sglEErrorCode c) 
{
  if (_libStatus == SGL_NO_ERROR)
    _libStatus = c;
}

//---------------------------------------------------------------------------
// sglGetError()
//---------------------------------------------------------------------------
sglEErrorCode sglGetError(void) 
{
  sglEErrorCode ret = _libStatus;
  _libStatus = SGL_NO_ERROR;
  return ret;
}

//---------------------------------------------------------------------------
// sglGetErrorString()
//---------------------------------------------------------------------------
const char* sglGetErrorString(sglEErrorCode error)
{
  static const char *errStrigTable[] = 
  {
    "Operation succeeded",
    "Invalid argument(s) to a call",
    "Invalid enumeration argument(s) to a call",
    "Invalid call",
    "Quota of internal resources exceeded",
    "Internal library error",
    "Matrix stack overflow",
    "Matrix stack underflow",
    "Insufficient memory to finish the requested operation"
  };

  if ((int)error < (int)SGL_NO_ERROR || (int)error > (int)SGL_OUT_OF_MEMORY)
    return "Invalid value passed to sglGetErrorString()"; 

  return errStrigTable[(int)error];
}

//---------------------------------------------------------------------------
// Initialization functions
//---------------------------------------------------------------------------

void sglInit(void) {
  _contextManager = new ContextManager();
}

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
    Context* toBeDeleted = _contextManager->contexts.at(id);
    delete toBeDeleted;
    _contextManager->contexts.erase(id);
  }
  catch (std::out_of_range& e) {
    setErrCode(SGL_INVALID_VALUE);
  }
}

void sglSetContext(int id) {
  try {
    Context* c = _contextManager->contexts.at(id);
    _contextManager->currentContext = c;
  }
  catch (std::out_of_range& e) {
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

bool sglIsValidOperation()
{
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
  _contextManager->currentContext->clearColor = { r, g, b, 1};
}

void sglClear(unsigned what) {
  if (what >> 2) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  Context* c = _contextManager->currentContext;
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
    std::fill(c->depthBuffer, c->depthBuffer + (size - 1), FLT_MAX);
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
  }
  else if (mode == 8) {
    _contextManager->currentContext->isDrawing = true;
  }
  else {
    setErrCode(SGL_INVALID_ENUM);
  }
}

void sglEnd(void) {
  Context* c = _contextManager->currentContext;
  if (c == nullptr || !c->isDrawing) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  c->draw();
  c->isDrawing = false;
}

void sglVertex4f(float x, float y, float z, float w) {
  _contextManager->currentContext->VAO.push_back({ x,y,z,w });
}

void sglVertex3f(float x, float y, float z) {
  _contextManager->currentContext->VAO.push_back({ x,y,z,1 });
}

void sglVertex2f(float x, float y) {
  _contextManager->currentContext->VAO.push_back({ x,y,0,1 });
}

void sglCircle(float x, float y, float z, float radius) {
  if (!sglIsValidOperation()) {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (radius < 0) {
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
  if (a < 0 || b < 0) {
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
  if (radius < 0) {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }
  _contextManager->currentContext->drawArc(x, y, z, radius, from, to);
}

//---------------------------------------------------------------------------
// Transform functions
//---------------------------------------------------------------------------

void sglMatrixMode(sglEMatrixMode mode)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
  if (mode != SGL_MODELVIEW && mode != SGL_PROJECTION) {
      setErrCode(SGL_INVALID_ENUM);
      return;
  }
 
  _contextManager->currentContext->matrixMode = mode;
}

void sglPushMatrix(void) 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
  float* duplicate = new float[16];
  memcpy(duplicate, _contextManager->currentContext->currentMatrix, 16 * sizeof(float));
  _contextManager->currentContext->getCurrentStack()->push(duplicate);
}

void sglPopMatrix(void) 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

  std::stack<float*>* s = _contextManager->currentContext->getCurrentStack();
  if (s->size() <= 1) {
      // nejsem si jisty pouzitim funkci "setErrCode" a "sglGetError"
      setErrCode(SGL_STACK_UNDERFLOW);
      return;
  }
  s->pop();
}

void sglLoadIdentity(void)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
  memcpy(_contextManager->currentContext->currentMatrix, identity4x4, 16 * sizeof(float));
}

void sglLoadMatrix(const float *matrix)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

  memcpy(_contextManager->currentContext->currentMatrix, matrix, 16 * sizeof(float));
}

void sglMultMatrix(const float *matrix)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

  int lineSize = 4;
  float* newMatrix = new float[16];
  float* currentMatrix = _contextManager->currentContext->currentMatrix;
  float sum;
  for (int col = 0; col < lineSize; col += 1) {
    for (int row = 0; row < lineSize; row += 1) {
      sum = 0;
      for (int c = 0; c < lineSize; c += 1) {
          sum += currentMatrix[row + c * lineSize] * matrix[col * lineSize + c];
      }
      newMatrix[row * lineSize + col] = sum;
    }
  }

  sglLoadMatrix(newMatrix);
  delete[] newMatrix;
}

void sglTranslate(float x, float y, float z) 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

    float * mat = _contextManager->currentContext->currentMatrix;
    mat[12] += x;
    mat[13] += y;
    mat[14] += z;
}

void sglScale(float scalex, float scaley, float scalez)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

  float* currentMatrix = _contextManager->currentContext->currentMatrix;
  for (int i = 0; i < 3; i+=1) {
    currentMatrix[i]     *= scalex;
    currentMatrix[i + 4] *= scaley;
    currentMatrix[i + 7] *= scalez;
  }
}

void sglRotate2D(float angle, float centerx, float centery) 
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    float* matrix = new float[16];
    float cosAlpha = cos(angle);
    float sinAlpha = sin(angle);
    
    matrix[0] = matrix[5] = cosAlpha;
    matrix[1] = -sinAlpha;
    matrix[4] = sinAlpha;
    matrix[12] = centerx * cosAlpha + centery * sinAlpha - centerx;
    matrix[13] = -centerx * sinAlpha + centery * cosAlpha - centery;
    matrix[10] = matrix[15] = 1;
    matrix[2] = matrix[3] = matrix[6] = matrix[7] = matrix[8] = matrix[9] = matrix[11] = matrix[14] = 0;

    sglMultMatrix(matrix);
    delete[] matrix;
}

void sglRotateY(float angle)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    float* matrix = new float[16];
    float cosAlpha = cos(angle);
    float sinAlpha = sin(angle);

    matrix[0] = matrix[10] = cosAlpha;
    matrix[2] = -sinAlpha;
    matrix[8] = sinAlpha;
    matrix[5] = matrix[15] = 1;
    matrix[1] = matrix[3] = matrix[4] = matrix[6] = matrix[7] = matrix[9] = matrix[11] = matrix[12] = matrix[13] = matrix[14] = 0;

    sglMultMatrix(matrix);
    delete[] matrix;
}

void sglOrtho(float left, float right, float bottom, float top, float near, float far)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

    float* matrix = new float[16];
    matrix[0] = 2 / (right - left);
    matrix[5] = 2 / (top - bottom);
    matrix[10] = -2 / (far - near);
    matrix[12] = -(right + left) / (right - left);
    matrix[13] = -(top + bottom) / (top - bottom);
    matrix[14] = -(far + near) / (far - near);
    matrix[15] = 1;
    matrix[1] = matrix[2] = matrix[3] = matrix[4] = matrix[6] = matrix[7] = matrix[8] = matrix[9] = matrix[11] = 0;

    sglMultMatrix(matrix);
    delete[] matrix;
}

void sglFrustum(float left, float right, float bottom, float top, float near, float far)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }

    float* matrix = new float[16];
    matrix[0] = 2 * near / (right - left);
    matrix[5] = 2 * near / (top - bottom);
    matrix[10] = -(far + near) / (far - near);
    matrix[8] = (right + left) / (right - left);
    matrix[9] = (top + bottom) / (top - bottom);
    matrix[11] = -1;
    matrix[14] = 2 * far * near / (far - near);
    matrix[1] = matrix[2] = matrix[3] = matrix[4] = matrix[6] = matrix[7] = matrix[12] = matrix[13] = matrix[15] = 0;

    sglMultMatrix(matrix);
    delete[] matrix;
}

void sglViewport(int x, int y, int width, int height)
{
    if (!sglIsValidOperation()) {
        setErrCode(SGL_INVALID_OPERATION);
        return;
    }
    if (width < 0 || height < 0) {
      setErrCode(SGL_INVALID_VALUE);
      return;
    }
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
  _contextManager->currentContext->drawColor = { r,g,b,1 };
}

void sglAreaMode(sglEAreaMode mode) {}

void sglPointSize(float size) {}

void sglEnable(sglEEnableFlags cap) {}

void sglDisable(sglEEnableFlags cap) {}

//---------------------------------------------------------------------------
// RayTracing oriented functions
//---------------------------------------------------------------------------

void sglBeginScene() {}

void sglEndScene() {}

void sglSphere(const float x,
               const float y,
               const float z,
               const float radius) 
{}

void sglMaterial(const float r,
                 const float g,
                 const float b,
                 const float kd,
                 const float ks,
                 const float shine,
                 const float T,
                 const float ior) 
{}

void sglPointLight(const float x,
                   const float y,
                   const float z,
                   const float r,
                   const float g,
                   const float b) 
{}

void sglRayTraceScene() {}

void sglRasterizeScene() {}

void sglEnvironmentMap(const int width,
                       const int height,
                       float *texels)
{}

void sglEmissiveMaterial(const float r,
                         const float g,
                         const float b,
                         const float c0,
                         const float c1,
                         const float c2)
{}