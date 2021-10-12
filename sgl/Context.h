#pragma once
#include <vector>
#include <stack>
#include <math.h> 

#include "utils.h"


class Context
{
	public:
		// Init parameters
		int id;
		int width;
		int height;

		// Drawing buffers
		float* colorBuffer;
		float* depthBuffer;

		// Drawing properties
		Color clearColor;
		Color drawColor;
		int pointSize;
		bool isDrawing;
		sglEElementType drawingMode;
		std::vector<Vertex> VAO;

		// Transformation properties
		sglEMatrixMode matrixMode;
		float* currentMatrix;
		std::stack<float*>* getCurrentStack();

		// Methods
		Context(int id, int width, int height);
		void draw();
		void drawCircle(float x, float y, float z, float radius);
		void drawEllipse(float x, float y, float z, float a, float b);
		void drawArc(float x, float y, float z, float radius, float from, float to);
		~Context();

	private:
		int _bufferSize;
		std::stack<float*> _transStacks[2];
		void _transformVAO();
		void _drawPoint(int x, int y);
		void _drawLine(int x0, int y0, int x1, int y1);
		void _drawPoints();
		void _drawLines();
		void _drawLineStrip();
		void _drawLineLoop();
		Vertex _transformPoint(Vertex& v);
		void _setSymPoint(int x, int y, int xc, int yc);
		void fromHommogenous(Vertex& v);
		void normalize(Vertex& v);
};