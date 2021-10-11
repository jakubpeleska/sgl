#include "Context.h"

Context::Context(int id, int width, int height) {
	this->id = id;
	this->width = width;
	this->height = height;
	_bufferSize = width * height;
	colorBuffer = new float[3 * width * height];
	clearColor = { 0, 0, 0, 1 };
	depthBuffer = new float[width * height];
	currentMatrix = new float[16];
	matrixMode = SGL_MODELVIEW;
	isDrawing = false;
}

void Context::draw()
{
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
			this->_drawLineLoop();
			break;
		case SGL_TRIANGLES:
		case SGL_POLYGON:
		case SGL_AREA_LIGHT:
			break;
		default:
			break;
	}
	this->VAO.clear();
}

void Context::drawCircle(float x, float y, float z, float radius)
{
}

void Context::drawEllipse(float x, float y, float z, float a, float b)
{
}

void Context::drawArc(float x, float y, float z, float radius, float from, float to)
{
}

std::stack<float*>* Context::getCurrentStack()
{
	return &_transStacks[matrixMode];
}

Context::~Context(void) {
	delete[] colorBuffer;
	colorBuffer = NULL;
	delete[] depthBuffer;
	depthBuffer = NULL;
	delete[] currentMatrix;
	currentMatrix = NULL;
}

void Context::_transformVAO()
{
	// Parallelization and vector operations possible here
	for (int i = 0; i < VAO.size(); i++)
	{
		Vertex v = VAO[i];
		VAO[i].x =
			currentMatrix[0] * v.x +
			currentMatrix[4] * v.y +
			currentMatrix[8] * v.z +
			currentMatrix[12] * v.w;
		VAO[i].y =
			currentMatrix[1] * v.x +
			currentMatrix[5] * v.y +
			currentMatrix[9] * v.z +
			currentMatrix[13] * v.w;
		VAO[i].z =
			currentMatrix[2] * v.x +
			currentMatrix[6] * v.y +
			currentMatrix[10] * v.z +
			currentMatrix[14] * v.w;
		VAO[i].w =
			currentMatrix[3] * v.x +
			currentMatrix[7] * v.y +
			currentMatrix[11] * v.z +
			currentMatrix[15] * v.w;
	}
}

void Context::_drawPoint(int x, int y)
{
	const int index = (width * y + x) * 3;
	if (index < 0 || index >= _bufferSize * 3) return;
	colorBuffer[index] = drawColor.r;
	colorBuffer[index + 1] = drawColor.g;
	colorBuffer[index + 2] = drawColor.b;
}

void Context::_drawLine(int x0, int y0, int x1, int y1)
{
	int delta2X = (x1 - x0)*2, delta2Y = (y1 - y0)*2, pi = delta2Y - (x1 - x0);
	int signX = (delta2X > 0) - (delta2X < 0), signY = (delta2Y > 0) - (delta2Y < 0);
	float m = std::abs((float)delta2Y / (float)delta2X);
	delta2X *= signX;
	delta2Y *= signY;

	_drawPoint(x0, y0);
	if (m > 1) {
		for (int x = x0, y = y0; y != y1; y += signY)
		{
			pi += delta2X;
			if (pi >= 0)
			{
				x += signX;
				pi -= delta2Y;
			}
			_drawPoint(x, y);
		}
	}
	else {
		for (int x = x0, y = y0; x != x1; x += signX)
		{
			pi += delta2Y;
			if (pi >= 0)
			{
				y += signY;
				pi -= delta2X;
			}
			_drawPoint(x, y);
		}
	}
}

void Context::_drawPoints()
{
	for (int i = 0; i < VAO.size(); i++)
	{
		// ignoring rounding
		_drawPoint(VAO[i].x, VAO[i].y);
	}
}

void Context::_drawLines()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i+=2)
	{
		// ignoring rounding
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
}

void Context::_drawLineStrip()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i++)
	{
		// ignoring rounding
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
}

void Context::_drawLineLoop()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i++)
	{
		// ignoring rounding
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
	_drawLine(VAO[last].x, VAO[last].y, VAO[0].x, VAO[0].y);
}

