#pragma once
#include <stack>
#include "sgl.h"

class InitManager
{
	//---------------------------------------------------------------------------
	// Matrix transformation stacks and transformation matrices
	//---------------------------------------------------------------------------
	std::stack<float*> _transStacks[2];
	sglEMatrixMode _matrixMode;
	float* _currentMatrix;
};

