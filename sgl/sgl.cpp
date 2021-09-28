//---------------------------------------------------------------------------
// sgl.cpp
// Empty implementation of the SGL (Simple Graphics Library)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------

#include <stack>
#include <iostream>
#include "sgl.h"

//---------------------------------------------------------------------------
// Matrix transformation stacks and transformation matrices
//---------------------------------------------------------------------------
std::stack<float*>* _transStacks;
sglEMatrixMode _matrixMode;
float* _currentMatrix;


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

void sglInit(void) {}

void sglFinish(void) {}

int sglCreateContext(int width, int height) {return 0;}

void sglDestroyContext(int id) {}

void sglSetContext(int id) {}

int sglGetContext(void) {return 0;}

float *sglGetColorBufferPointer(void) {return 0;}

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
    if (mode != SGL_MODELVIEW || mode != SGL_PROJECTION) {
        std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
        return;
    }
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    _matrixMode = mode;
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

    _transStacks[_matrixMode].push(_currentMatrix);
    // _currentMatrix = nullptr; maybe???
}

void sglPopMatrix(void) 
{
    if (_transStacks[_matrixMode].size() <= 1) {
        // nejsem si jisty pouzitim funkci "setErrCode" a "sglGetError"
        std::cerr << sglGetErrorString(SGL_STACK_UNDERFLOW) << std::endl;
        return;
    }
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    _transStacks[_matrixMode].pop();
}

void sglLoadIdentity(void)
{
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    int len = sizeof(_currentMatrix) / sizeof(float);
    int lineSize = sqrt(len);
    for (int i = 0; i < lineSize; i+=1) {
        for (int j = 0; j < lineSize; j += 1) {
            if (i == j) {
                _currentMatrix[i * lineSize + j] = 1;
            }
            else {
                _currentMatrix[i * lineSize + j] = 0;
            }
        }
    }
}

void sglLoadMatrix(const float *matrix)
{
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    delete(_currentMatrix);
    int sizeOfMatrix = sizeof(matrix) / sizeof(float);
    _currentMatrix = new float [sizeOfMatrix];
    for (int i = 0; i < sizeOfMatrix; i += 1) {
        _currentMatrix[i] = matrix[i];
    }

}

void sglMultMatrix(const float *matrix)
{
    // TODO
    //if (context not allocated or or this function is called from sglBegin or sglEnd){
    //  std::cerr << sglGetErrorString(SGL_INVALID_ENUM) << std::endl;
    //  return;
    //}

    int len = sizeof(_currentMatrix) / sizeof(float);
    int lineSize = sqrt(len);
    float* newMatrix = new float[len];
    float sum;

    for (int row = 0; row < lineSize; row += 1) {
        for (int col = 0; col < lineSize; col += 1) {
            sum = 0;
            for (int c = 0; c < lineSize; c += 1) {
                sum += _currentMatrix[row * lineSize + c] * matrix[col + c * lineSize];
            }
            newMatrix[row * lineSize + col] = sum;
        }
    }

    sglLoadMatrix(newMatrix);
    delete(newMatrix);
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

    // pochopil jsem, ze aplikace matic pri nasobeni je v poradi C*M, jednotlivymi konstantami budu tedy multiplikovat sloupce
    // vzhledem k tomu, ze jsou zadany 3 souradnice, budu spolehat na to, ze matice je ctvercova dimenze 3
    for (int i = 0; i < 3; i+=1) {
        _currentMatrix[i * 3]     *= scalex;
        _currentMatrix[i * 3 + 1] *= scaley;
        _currentMatrix[i * 3 + 2] *= scalez;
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