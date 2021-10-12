#include "Context.h"
#include <iostream>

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
	Vertex center = {x, y, z, 1};
	center = _transformPoint(center);
	//std::cout << "\nCircle:\n" << x << " " << y << " " << z << " , rad: " << radius << std::endl <<
	//	         "  Center: " << center.x << " " << center.y << " " << center.z << " " << center.w << std::endl;
	radius *= (float)sqrt((double)currentMatrix[0] * (double)currentMatrix[5] - (double)currentMatrix[1] * (double)currentMatrix[4]);
	//std::cout << "New rad: " << radius << std::endl << std::endl;
	float _x = 0, _y = radius;
	float p = 3.0f - 2.0f * radius;
	float fourX = 0, fourY = 4 * radius;
	/*
	for (int i = 0; i < 16; i += 1) {
		if ((i & 3) == 0)
			std::cout << std::endl;
		std::cout << currentMatrix[i] << " ";
	}
	std::cout << getCurrentStack()->size() << std::endl;*/
	while (_x <= _y) {
		//std::cout << "Part: " << _x << " " << _y << std::endl;
		_setSymPoint(_x, _y, center.x, center.y);
		if (p > 0){
			p -= fourY + 4;
			fourY -= 4;
			_y -= 1;
		}
		p += fourX + 6;
		fourX += 4;
		_x += 1;
	}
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

Vertex Context::_transformPoint(Vertex& v)
{
	Vertex ret;
	ret.x =
		currentMatrix[0] * v.x +
		currentMatrix[4] * v.y +
		currentMatrix[8] * v.z +
		currentMatrix[12] * v.w;
	ret.y =
		currentMatrix[1] * v.x +
		currentMatrix[5] * v.y +
		currentMatrix[9] * v.z +
		currentMatrix[13] * v.w;
	ret.z =
		currentMatrix[2] * v.x +
		currentMatrix[6] * v.y +
		currentMatrix[10] * v.z +
		currentMatrix[14] * v.w;
	ret.w =
		currentMatrix[3] * v.x +
		currentMatrix[7] * v.y +
		currentMatrix[11] * v.z +
		currentMatrix[15] * v.w;
	return ret;
}

void Context::_transformVAO()
{
	// Parallelization and vector operations possible here
	for (int i = 0; i < VAO.size(); i++)
		VAO[i] = _transformPoint(VAO[i]);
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
	float m = (float)delta2Y / (float)delta2X;

	if (m > 1) {
		for (int x = x0, y = y0; y <= y1; y++)
		{
			_drawPoint(x, y);
			pi += delta2X;
			if (pi >= 0)
			{
				x++;
				pi -= delta2Y;
			}
		}
		//_drawPoint(x1, y1);
	}
	else {
		for (int x = x0, y = y0; x <= x1; x++)
		{
			_drawPoint(x, y);
			pi += delta2Y;
			if (pi >= 0)
			{
				y++;
				pi -= delta2X;
			}
		}
		//_drawPoint(x1, y1);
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
	const int length = VAO.size();
	for (int i = 0; i < length; i+=2)
	{
		if (i + 1 == length) return;
		// ignoring rounding
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
}

void Context::_drawLineStrip()
{
}

void Context::_drawLineLoop()
{
}

void Context::_setSymPoint(int x, int y, int xc, int yc)
{
	/*
	std::cout << "x: " << x << ", y: " << y << ", center x: " << xc << ", center y: " << yc << std::endl;

	std::cout << "x: " << xc + x << ", y: " << yc + y << std::endl;
	std::cout << "x: " << xc - x << ", y: " << yc + y << std::endl;
	std::cout << "x: " << xc + y << ", y: " << yc + x << std::endl;
	std::cout << "x: " << xc + y << ", y: " << yc - x << std::endl;
	std::cout << "x: " << xc + x << ", y: " << yc - y << std::endl;
	std::cout << "x: " << xc - x << ", y: " << yc - y << std::endl;
	std::cout << "x: " << xc - y << ", y: " << yc - x << std::endl;
	std::cout << "x: " << xc - y << ", y: " << yc + x << std::endl;*/

	_drawPoint(xc+x, yc+y);
	_drawPoint(xc-x, yc+y);
	_drawPoint(xc+y, yc+x);
	_drawPoint(xc+y, yc-x);
	_drawPoint(xc+x, yc-y);
	_drawPoint(xc-x, yc-y);
	_drawPoint(xc-y, yc-x);
	_drawPoint(xc-y, yc+x);

}

void Context::normalize(Vertex& v)
{
	if (!(v.w == 0.0 || v.w == 1.0))
		return;
	float size = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	if (size == 1.0)
		return;
	v.x /= size;
	v.y /= size;
	v.z /= size;
}

void Context::fromHommogenous(Vertex& v)
{
	if (v.w == 1 || v.w == 0)
		return;
	v.x /= v.w;
	v.y /= v.w;
	v.z /= v.w;
	v.w = 1;
}