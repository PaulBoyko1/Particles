#pragma once
#include "Matrices.h"
#include <vector>
#include <SFML/Graphics.hpp>
const float G = 1000; //Gravity
const float TTL = 5.0; //Time To Live
const float SCALE = 0.999;
using namespace Matrices;
using namespace sf;
class Particle : public Drawable
{
public:
  Particle(RenderTarget& target, int numPoints, Vector2i mouseClickPosition);
  // Draw using the target's current Cartesian particle view.
  virtual void draw(RenderTarget& target, RenderStates states) const override;
  // Conservative intersection with an axis-aligned world-space view.
  bool intersects(const sf::FloatRect& bounds) const;
  // Append independent triangles to a reusable scene buffer, in fan order.
  void appendTriangles(std::vector<sf::Vertex>& vertices) const;
  void update(float dt);
  double getTTL() const { return m_ttl; }
  Vector2f getCenter() const { return m_centerCoordinate; }
  Vector2f getVertexPosition(int index) const { return Vector2f(m_A(0, index), m_A(1, index)); }
  //Functions for unit testing
  bool almostEqual(double a, double b, double eps = 0.0001);
  bool unitTests();
private:
  double m_ttl;
  int m_numPoints;
  Vector2f m_centerCoordinate;
  float m_radiansPerSec;
  float m_vx;
  float m_vy;
  Color m_color1;
  Color m_color2;
  Matrix m_A;
  ///rotate Particle by theta radians counter-clockwise
  ///construct a RotationMatrix R, left mulitply it to m_A
  void rotate(double theta);
  ///Scale the size of the Particle by factor c
  ///construct a ScalingMatrix S, left multiply it to m_A
  void scale(double c);
  ///shift the Particle by (xShift, yShift) coordinates
  ///construct a TranslationMatrix T, add it to m_A
  void translate(double xShift, double yShift);
};
