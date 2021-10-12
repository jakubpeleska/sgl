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
	_viewport = { 0,0, width / 2, height / 2 };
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

void Context::drawCircle(float cx, float cy, float cz, float radius)
{
	Vertex center = {cx, cy, cz, 1};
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
		_draw8Points(_x, _y, center.x, center.y);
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

void Context::drawEllipse(float cx, float cy, float cz, float a, float b)
{
	float aSqr2 = 2 * a * a;
	float bSqr2 = 2 * b * b;
	float x = a, y = 0;
	float deltaX = b * b * (1 - 2 * a);
	float deltaY = a * a;
	float p = 0;
	float limitX = bSqr2 * a;
	float limitY = 0;
	while (limitX >= limitY) {
		_draw4Points(x, y, cx, cy, cz);
		y++;
		limitY += aSqr2;
		p += deltaY;
		deltaY += aSqr2;
		if (2 * p + deltaX > 0) {
			x--;
			limitX -= bSqr2;
			p += deltaX;
			deltaX += bSqr2;
		}
	}
	x = 0, y = b;
	deltaX = b * b;
	deltaY = a * a * (1 - 2 * b);
	p = 0;
	limitX = 0;
	limitY = aSqr2 * b;
	while (limitX <= limitY) {
		_draw4Points(x, y, cx, cy, cz);
		x++;
		limitX += bSqr2;
		p += deltaX;
		deltaX += bSqr2;
		if (2 * p + deltaY > 0) {
			y--;
			limitY -= aSqr2;
			p += deltaY;
			deltaY += aSqr2;
		}
	}
}

void Context::drawArc(float cx, float cy, float cz, float radius, float from, float to)
{
	float step = abs(to - from) / 40;
	Vertex last = _transformPoint({ cx + cos(from) * radius, cy + sin(from) * radius, cz, 1 });
	for (int i = 1; i <= 40; i++) {
		float angle = step * i + from;
		Vertex v = _transformPoint({ cx + cos(angle)*radius, cy + sin(angle) * radius, cz, 1 });
		_drawLine(last.x, last.y, v.x, v.y);
		last = v;
	}
}

std::stack<float*>* Context::getCurrentStack()
{
	return &_transStacks[matrixMode];
}

void Context::setViewportTransform(int x, int y, int width, int height)
{
	_viewport = { x,y,width / 2, height / 2 };
}

Context::~Context(void) {
	delete[] colorBuffer;
	colorBuffer = NULL;
	delete[] depthBuffer;
	depthBuffer = NULL;
	delete[] currentMatrix;
	currentMatrix = NULL;
}

Vertex Context::_transformPoint(Vertex v) 
{
	Vertex ret = {
		currentMatrix[0] * v.x +
		currentMatrix[4] * v.y +
		currentMatrix[8] * v.z +
		currentMatrix[12] * v.w,
		currentMatrix[1] * v.x +
		currentMatrix[5] * v.y +
		currentMatrix[9] * v.z +
		currentMatrix[13] * v.w,
		currentMatrix[2] * v.x +
		currentMatrix[6] * v.y +
		currentMatrix[10] * v.z +
		currentMatrix[14] * v.w,
		currentMatrix[3] * v.x +
		currentMatrix[7] * v.y +
		currentMatrix[11] * v.z +
		currentMatrix[15] * v.w
	};
	ret.x = (ret.x + 1) * _viewport.widthHalf + _viewport.x;
	ret.y = (ret.y + 1) * _viewport.heightHalf + _viewport.y;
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
	int deltaX = abs(x1 - x0), deltaY = -abs(y1 - y0);
	int signX = x0 < x1 ? 1 : -1, signY = y0 < y1 ? 1 : -1;
	int p = deltaX + deltaY;
	int p_2;
	int x = x0, y = y0;

	while (x != x1 || y != y1) {
		_drawPoint(x, y);
		p_2 = p << 1;
		if (p_2 >= deltaY) {
			x += signX;
			p += deltaY; 
		}
		if (p_2 <= deltaX) {
			y += signY;
			p += deltaX; 
		}
	}
}

void Context::_drawPoints()
{
	for (int i = 0; i < VAO.size(); i++)
	{
		_drawPoint(VAO[i].x, VAO[i].y);
	}
}

void Context::_drawLines()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i+=2)
	{
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
}

void Context::_drawLineStrip()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i++)
	{
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
}

void Context::_drawLineLoop()
{
	const int last = VAO.size() - 1;
	for (int i = 0; i < last; i++)
	{
		_drawLine(VAO[i].x, VAO[i].y, VAO[i + 1].x, VAO[i + 1].y);
	}
	_drawLine(VAO[last].x, VAO[last].y, VAO[0].x, VAO[0].y);
}

void Context::_draw4Points(int x, int y, float cx, float cy, float cz) {
	Vertex v1 = _transformPoint({ cx + x, cy + y, cz, 1 });
	Vertex v2 = _transformPoint({ cx - x, cy + y, cz, 1 });
	Vertex v3 = _transformPoint({ cx + x, cy - y, cz, 1 });
	Vertex v4 = _transformPoint({ cx - x, cy - y, cz, 1 });
	_drawPoint(v1.x, v1.y);
	_drawPoint(v2.x, v2.y);
	_drawPoint(v3.x, v3.y);
	_drawPoint(v4.x, v4.y);
}

void Context::_draw8Points(int x, int y, int cx, int cy) {
	_drawPoint(cx + x, cy + y);
	_drawPoint(cx - x, cy + y);
	_drawPoint(cx + x, cy - y);
	_drawPoint(cx - x, cy - y);
	_drawPoint(cx + y, cy + x);
	_drawPoint(cx - y, cy + x);
	_drawPoint(cx + y, cy - x);
	_drawPoint(cx - y, cy - x);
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