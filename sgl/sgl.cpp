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

//---------------------------------------------------------------------------
// Drawing functions
//---------------------------------------------------------------------------

void sglClearColor(float r, float g, float b, float alpha) {}

void sglClear(unsigned what) {}

void sglBegin(sglEElementType mode) {}

void sglEnd(void) {}

void sglVertex4f(float x, float y, float z, float w) {}

void sglVertex3f(float x, float y, float z) {}

void sglVertex2f(float x, float y) {}

void sglCircle(float x, float y, float z, float radius) {}

void sglEllipse(float x, float y, float z, float a, float b) {}

void sglArc(float x, float y, float z, float radius, float from, float to) {}

//---------------------------------------------------------------------------
// Transform functions
//---------------------------------------------------------------------------

void sglMatrixMode(sglEMatrixMode mode)
{
  if (mode != SGL_MODELVIEW && mode != SGL_PROJECTION) {
      std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
      return;
  }
  // TODO
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}

  _contextManager->currentContext->matrixMode = mode;
}

void sglPushMatrix(void) 
{
  // TODO
  //if (_transStacks[_matrixMode] vytvori overflow) {
  //    std::cerr << sglGetErrorString(SGL_STACK_UNDERFLOW) << std::endl;
  //    return;
  //}
    
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}
  float* duplicate = new float[16];
  memcpy(duplicate, _contextManager->currentContext->currentMatrix, 16 * sizeof(float));
  _contextManager->currentContext->getStack()->push(duplicate);
}

void sglPopMatrix(void) 
{
  std::stack<float*>* s = _contextManager->currentContext->getStack();
  if (s->size() <= 1) {
      // nejsem si jisty pouzitim funkci "setErrCode" a "sglGetError"
      std::cerr << sglGetErrorString(SGL_STACK_UNDERFLOW) << std::endl;
      return;
  }
  // TODO
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}

  s->pop();
}

void sglLoadIdentity(void)
{
  // TODO
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}
  memcpy(_contextManager->currentContext->currentMatrix, identity4x4, 16 * sizeof(float));
}

void sglLoadMatrix(const float *matrix)
{
  // TODO
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}

  memcpy(_contextManager->currentContext->currentMatrix, matrix, 16 * sizeof(float));
}

void sglMultMatrix(const float *matrix)
{
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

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
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    // TODO
    // nejsem si jisty, zdali je matice v homogennich souradnicich, ci ne. 
}

void sglScale(float scalex, float scaley, float scalez)
{
  // TODO
  //if (context not allocated or or this function is called from sglBegin or sglEnd){
  //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
  //  return;
  //}

  float* currentMatrix = _contextManager->currentContext->currentMatrix;
  for (int i = 0; i < 3; i+=1) {
    currentMatrix[i]     *= scalex;
    currentMatrix[i + 4] *= scaley;
    currentMatrix[i + 7] *= scalez;
  }
}

void sglRotate2D(float angle, float centerx, float centery) {}

void sglRotateY(float angle) {}

void sglOrtho(float left, float right, float bottom, float top, float near, float far) {}

void sglFrustum(float left, float right, float bottom, float top, float near, float far) {}

void sglViewport(int x, int y, int width, int height) {}

//---------------------------------------------------------------------------
// Attribute functions
//---------------------------------------------------------------------------

void sglColor3f(float r, float g, float b) {}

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