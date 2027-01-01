#include "Particle.h"
#include "ParticleCoordinates.h"
#include "ParticleRandom.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr double pi = 3.14159265358979323846;
int validatedPointCount(int count) {
	if (count < 3) throw std::invalid_argument("Particle needs at least three perimeter points");
	return count;
}
}

Particle::Particle(RenderTarget& target, int numPoints, Vector2i mouseClickPosition) : m_A(2, validatedPointCount(numPoints)) {
	m_ttl = TTL;

	m_numPoints = numPoints;
	m_radiansPerSec = particleRandom().unit() * pi;
	m_centerCoordinate = target.mapPixelToCoords(mouseClickPosition, particleView(target.getSize()));
	m_vx = particleRandom().below(401) + 100;
	m_vy = particleRandom().below(401) + 100;
	if (particleRandom().below(2) != 0) m_vx *= -1;
	m_color1 = Color::White;
	Uint8 RGB[3];
	for (int i = 0; i < 3; i++) RGB[i] = particleRandom().below(256);
	m_color2 = Color(RGB[0], RGB[1], RGB[2]);
	float theta = particleRandom().unit() * (pi / 2.0);
	float dTheta = 2 * pi / numPoints;
	// from j to numPoints?
	for (int j = 0; j < numPoints; j++) {
		float dx, dy;
		int r;
		r = particleRandom().below(61) + 20;
		dx = r * cos(theta);
		dy = r * sin(theta);
		m_A(0, j) = m_centerCoordinate.x + dx;
		m_A(1, j) = m_centerCoordinate.y + dy;
		theta += dTheta;
	}
}
void Particle::draw(RenderTarget& target, RenderStates states) const {
	VertexArray lines(TriangleFan, m_numPoints + 2);
	lines[0].position = m_centerCoordinate;
	lines[0].color = m_color1;

	for (int j = 1; j <= m_numPoints; j++) {
		lines[j].position = getVertexPosition(j - 1);
		lines[j].color = m_color2;
	}
	// Close the fan using the exact first vertex, not a second random radius.
	lines[m_numPoints + 1] = lines[1];
	target.draw(lines, states);
	
}
bool Particle::intersects(const sf::FloatRect& bounds) const {
    // Most visible particles have their center inside the view.
    if (bounds.contains(m_centerCoordinate)) return true;
    float minX = m_centerCoordinate.x, maxX = minX;
    float minY = m_centerCoordinate.y, maxY = minY;
    for (int j = 0; j < m_numPoints; ++j) {
        const auto vertex = getVertexPosition(j);
        minX = std::min(minX, vertex.x);
        maxX = std::max(maxX, vertex.x);
        minY = std::min(minY, vertex.y);
        maxY = std::max(maxY, vertex.y);
    }
    // Conservative inclusive bounds: keep partial and touching particles.
    return maxX >= bounds.left && minX <= bounds.left + bounds.width &&
           maxY >= bounds.top && minY <= bounds.top + bounds.height;
}
void Particle::appendTriangles(std::vector<sf::Vertex>& vertices) const {
    const sf::Vertex center(m_centerCoordinate, m_color1);
    for (int j = 0; j < m_numPoints; ++j) {
        vertices.push_back(center);
        vertices.emplace_back(getVertexPosition(j), m_color2);
        vertices.emplace_back(getVertexPosition((j + 1) % m_numPoints), m_color2);
    }
}
void Particle::update(float dt) {
	if (!std::isfinite(dt) || dt <= 0.0f || m_ttl <= 0.0f) return;
	const double step = std::min(static_cast<double>(dt), m_ttl);
	m_ttl -= step;
	// Compose the rotation, shrink and translation into one affine pass.
	// This avoids allocating intermediate matrices on every frame.
	const double angle = step * m_radiansPerSec;
	const double growth = std::pow(SCALE, step * 60.0);
	const double c = growth * std::cos(angle);
	const double s = growth * std::sin(angle);
	// Integrate constant acceleration using the initial vertical velocity.
	const double dx = m_vx * step;
	const double dy = m_vy * step - 0.5 * G * step * step;
	const double cx = m_centerCoordinate.x;
	const double cy = m_centerCoordinate.y;
	for (int j = 0; j < m_numPoints; ++j) {
		const double x = m_A(0, j) - cx;
		const double y = m_A(1, j) - cy;
		m_A(0, j) = c * x - s * y + cx + dx;
		m_A(1, j) = s * x + c * y + cy + dy;
	}
	m_vy -= G * step;
	m_centerCoordinate.x += dx;
	m_centerCoordinate.y += dy;
}
void Particle::translate(double xShift, double yShift) {
	TranslationMatrix T(xShift, yShift, m_numPoints);
	m_A = m_A + T;
	m_centerCoordinate.x += xShift;
	m_centerCoordinate.y += yShift;
}
void Particle::rotate(double theta) {
	Vector2f temp(m_centerCoordinate);
	translate(-m_centerCoordinate.x, -m_centerCoordinate.y);
	RotationMatrix R(theta);
	m_A = R * m_A;
	translate(temp.x, temp.y);
}
void Particle::scale(double c) {
	Vector2f temp(m_centerCoordinate);
	translate(-m_centerCoordinate.x, -m_centerCoordinate.y);
	ScalingMatrix S(c);
	m_A = S * m_A;
	translate(temp.x, temp.y);
}

bool Particle::almostEqual(double a, double b, double eps)
{
	return fabs(a - b) < eps;
}

bool Particle::unitTests()
{
    int score = 0;

    cout << "Testing RotationMatrix constructor...";
    double theta = pi / 4.0;
    RotationMatrix r(pi / 4);
    if (r.getRows() == 2 && r.getCols() == 2 && almostEqual(r(0, 0), cos(theta))
        && almostEqual(r(0, 1), -sin(theta))
        && almostEqual(r(1, 0), sin(theta))
        && almostEqual(r(1, 1), cos(theta)))
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    cout << "Testing ScalingMatrix constructor...";
    ScalingMatrix s(1.5);
    if (s.getRows() == 2 && s.getCols() == 2
        && almostEqual(s(0, 0), 1.5)
        && almostEqual(s(0, 1), 0)
        && almostEqual(s(1, 0), 0)
        && almostEqual(s(1, 1), 1.5))
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    cout << "Testing TranslationMatrix constructor...";
    TranslationMatrix t(5, -5, 3);
    if (t.getRows() == 2 && t.getCols() == 3
        && almostEqual(t(0, 0), 5)
        && almostEqual(t(1, 0), -5)
        && almostEqual(t(0, 1), 5)
        && almostEqual(t(1, 1), -5)
        && almostEqual(t(0, 2), 5)
        && almostEqual(t(1, 2), -5))
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    
    cout << "Testing Particles..." << endl;
    cout << "Testing Particle mapping to Cartesian origin..." << endl;
    if (m_centerCoordinate.x != 0 || m_centerCoordinate.y != 0)
    {
        cout << "Failed.  Expected (0,0).  Received: (" << m_centerCoordinate.x << "," << m_centerCoordinate.y << ")" << endl;
    }
    else
    {
        cout << "Passed.  +1" << endl;
        score++;
    }

    cout << "Applying one rotation of 90 degrees about the origin..." << endl;
    Matrix initialCoords = m_A;
    rotate(pi / 2.0);
    bool rotationPassed = true;
    for (int j = 0; j < initialCoords.getCols(); j++)
    {
        if (!almostEqual(m_A(0, j), -initialCoords(1, j)) || !almostEqual(m_A(1, j), initialCoords(0, j)))
        {
            cout << "Failed mapping: ";
            cout << "(" << initialCoords(0, j) << ", " << initialCoords(1, j) << ") ==> (" << m_A(0, j) << ", " << m_A(1, j) << ")" << endl;
            rotationPassed = false;
        }
    }
    if (rotationPassed)
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    cout << "Applying a scale of 0.5..." << endl;
    initialCoords = m_A;
    scale(0.5);
    bool scalePassed = true;
    for (int j = 0; j < initialCoords.getCols(); j++)
    {
        if (!almostEqual(m_A(0, j), 0.5 * initialCoords(0,j)) || !almostEqual(m_A(1, j), 0.5 * initialCoords(1, j)))
        {
            cout << "Failed mapping: ";
            cout << "(" << initialCoords(0, j) << ", " << initialCoords(1, j) << ") ==> (" << m_A(0, j) << ", " << m_A(1, j) << ")" << endl;
            scalePassed = false;
        }
    }
    if (scalePassed)
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    cout << "Applying a translation of (10, 5)..." << endl;
    initialCoords = m_A;
    translate(10, 5);
    bool translatePassed = true;
    for (int j = 0; j < initialCoords.getCols(); j++)
    {
        if (!almostEqual(m_A(0, j), 10 + initialCoords(0, j)) || !almostEqual(m_A(1, j), 5 + initialCoords(1, j)))
        {
            cout << "Failed mapping: ";
            cout << "(" << initialCoords(0, j) << ", " << initialCoords(1, j) << ") ==> (" << m_A(0, j) << ", " << m_A(1, j) << ")" << endl;
            translatePassed = false;
        }
    }
    if (translatePassed)
    {
        cout << "Passed.  +1" << endl;
        score++;
    }
    else
    {
        cout << "Failed." << endl;
    }

    cout << "Score: " << score << " / 7" << endl;
    return score == 7;
}






