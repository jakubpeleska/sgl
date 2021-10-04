#pragma once
#include <stack>
#include "utils.h"

class Context
{
	public:
		int id;
		int width;
		int height;
		float* colorBuffer;
		float* depthBuffer;
		bool isDrawing;
		sglEMatrixMode matrixMode;
		float* currentMatrix;
		std::stack<float*>* getStack();
		Context(int id, int width, int height);
		~Context();

	private:
		std::stack<float*> _transStacks[2];
		
};