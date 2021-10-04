#include "Context.h"

Context::Context(int id, int width, int height) {
	this->id = id;
	this->width = width;
	this->height = height;
	this->colorBuffer = new float[3 * width * height];
	this->depthBuffer = new float[width * height];
	this->currentMatrix = new float[16];
	this->matrixMode = SGL_MODELVIEW;
	this->isDrawing = false;
}

std::stack<float*>* Context::getStack()
{
	return &this->_transStacks[this->matrixMode];
}

Context::~Context(void) {
	delete[] this->colorBuffer;
	this->colorBuffer = NULL;
	delete[] this->depthBuffer;
	this->depthBuffer = NULL;
	delete[] this->currentMatrix;
	this->currentMatrix = NULL;
}
