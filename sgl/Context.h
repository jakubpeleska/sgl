#pragma once

#include <stack>
#include <vector>

#include "sgl.h"
#include "utils.h"

class Context {
public:
  // Init parameters
  int id;
  int width;
  int height;

  // Drawing buffers
  float *colorBuffer;
  float *depthBuffer;

  // Drawing properties
  Color clearColor;
  Color drawColor;
  int pointSize;
  bool isDrawing;
  sglEElementType drawingMode;
  sglEAreaMode areaMode;
  std::vector<Vertex> VAO;

  // Transformation properties
  sglEMatrixMode matrixMode;
  float *currentMatrix;
  bool transformChanged;
  void updateTransformMatrix(bool fromCircle);
  std::stack<float *> *getCurrentStack();
  void setViewportTransform(int x, int y, int width, int height);

  /* 
  * ------------------------------------ PUBLIC METHODS -----------------------------------------
  */

  /// <summary>
  /// Constructor of a new context
  /// </summary>
  /// <param name="id">Identification number of the context</param>
  /// <param name="width">Width of the window used by the context</param>
  /// <param name="height">Heigth of the window used by the context</param>
  Context(int id, int width, int height);

  void draw();
  void transformVertex(Vertex* v);

  /// <summary>
  /// Draws a circle relative to a center in the distance equal to the radius.
  /// </summary>
  /// <param name="cx">X coordinate of a center</param>
  /// <param name="cy">Y coordinate of a center</param>
  /// <param name="cz">Z coordinate of a center</param>
  /// <param name="radius">Radius of the circle</param>
  void drawCircle(float cx, float cy, float cz, float radius);

  /// <summary>
  /// Draws an ellipse approximated by lines.
  /// The ellipse is relative to a center and is set by two distances from the center.
  /// </summary>
  /// <param name="cx">X coordinate of a center</param>
  /// <param name="cy">Y coordinate of a center</param>
  /// <param name="cz">Z coordinate of a center</param>
  /// <param name="a">The first distance</param>
  /// <param name="b">The second distance</param>
  void drawEllipse(float cx, float cy, float cz, float a, float b);

  /// <summary>
  /// Draws a circular arc which is in the position set by the center and its radius.
  /// The length of the arc is set by the radius and angles which set from which angle to which angle the arc will be drawn.
  /// If the to angle is smaller than from angle arc is drawn clockwise otherwise is drawn counterclockwise.
  /// </summary>
  /// <param name="cx">X coordinate of the center</param>
  /// <param name="cy">Y coordinate of the center</param>
  /// <param name="cz">Z coordinate of the center</param>
  /// <param name="radius">Radius of the arc</param>
  /// <param name="from">Angle from which the arc will be drawn</param>
  /// <param name="to">Angle that stops the drawning of the arc</param>
  void drawArc(float cx, float cy, float cz, float radius, float from, float to);
  ~Context();
  
  /*
   * ------------------------------------ PRIVATE PART --------------------------------------------------
   */

private:
  Viewport _viewport;
  int _bufferSize;
  std::stack<float *> _transStacks[2];
  float *_viewportMatrix;
  float *_transformMatrix;
  float *_fullTransformMatrix;

  /// <summary>
  /// Transforms all points in VAO according to the current matrix
  /// </summary>
  void _transformVAO();

  void _drawPoint(int x, int y);

  /// <summary>
  /// Draws a line according to two vertices
  /// </summary>
  /// <param name="x0">X coordinate of the first vertex</param>
  /// <param name="y0">Y coordinate of the first vertex</param>
  /// <param name="x1">X coordinate of the second vertex</param>
  /// <param name="y1">Y coordinate of the second vertex</param>
  void _drawLine(int x0, int y0, int x1, int y1);

  /// <summary>
  /// Draws a points loop according to the points stored in VAO
  /// </summary>
  void _drawPoints();
  void _drawCenter(Vertex* center);
  /// <summary>
  /// Draws lines according to the points stored in VAO
  /// </summary>
  void _drawLines();

  /// <summary>
  /// Draws a line strip according to the points stored in VAO
  /// </summary>
  void _drawLineStrip();

  /// <summary>
  /// Draws a line loop according to the points stored in VAO
  /// </summary>
  void _drawLineLoop();
  void _drawPolygon();
  void _drawTriangles();
  void _drawCircleBorder(Vertex* center, int radius);
  void _drawArcBorder(Vertex* center, float radius, float from, float to);
  void _drawArcFill(Vertex* center, float radius, float from, float to);
  void _fillArea(std::vector<Vertex>* points);

  /// <summary>
  /// Computes and transforms four points that are symmetrically spead in four quadrants from the center
  /// </summary>
  /// <param name="x">X coordinate of a vertex relative to a center</param>
  /// <param name="y">Y coordinate of a vertex relative to a center</param>
  /// <param name="cx">X coordinate of a center</param>
  /// <param name="cy">Y coordinate of a center</param>
  /// <param name="cz">Z coordinate of a center</param>
  void _draw4Points(int x, int y, float cx, float cy, float cz);

  /// <summary>
  /// Computes and transforms eight points that are symmetrically spead in four quadrants from the center
  /// </summary>
  /// <param name="x">X coordinate of a vertex relative to a center</param>
  /// <param name="y">Y coordinate of a vertex relative to a center</param>
  /// <param name="cx">X coordinate of a center</param>
  /// <param name="cy">Y coordinate of a center</param>
  void _draw8Points(int x, int y, int cx, int cy);

  /// <summary>
  /// Divides all coordinates by the fourth coordinate.
  /// </summary>
  /// <param name="v">Vertex to be transformed from homogeneous coordinates</param>
  void fromHomogeneous(Vertex *v);

  /// <summary>
  /// Sets the loength of a vector/vertex to 1.
  /// </summary>
  /// <param name="v">Vertex to be normalized</param>
  void normalize(Vertex *v);
};