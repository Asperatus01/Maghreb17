#include "main/collision_grid.hpp"
#include <cmath>
#include <algorithm>

// Создаём пустой вектор, где будет храниться, какие клетки считаются непроходимыми
void SolidGrid::init(unsigned tilesX, unsigned tilesY, unsigned tileSize)
{
	m_cell = tileSize;
	m_cols = tilesX;
	m_rows = tilesY;
	m_solid.assign(static_cast<std::size_t>(m_cols) * m_rows, false);
}

// Помечаем одну клетку, в пределах карты, как сплошную
void SolidGrid::markCell(int cx, int cy)
{
	if (cx >= 0 && cy >= 0 && cx < static_cast<int>(m_cols) && cy < static_cast<int>(m_rows))
		m_solid[static_cast<std::size_t>(cy) * m_cols + cx] = true;
}

// Проверяем, является ли клетка сплошной
bool SolidGrid::solidAtCell(int cx, int cy) const
{
	// За пределами карты — считаем стеной: из мира не выпасть
	if (cx < 0 || cy < 0 || cx >= static_cast<int>(m_cols) || cy >= static_cast<int>(m_rows))
		return true;
	return m_solid[static_cast<std::size_t>(cy) * m_cols + cx];
}

// Проверяем, попадает ли конкретная точка в мире (в пикселях) в сплошную клетку
bool SolidGrid::isSolidPoint(sf::Vector2f p) const
{
	return solidAtCell(static_cast<int>(std::floor(p.x / m_cell)),
		static_cast<int>(std::floor(p.y / m_cell)));
}


bool SolidGrid::isSolidRect(const sf::FloatRect& r) const
{
	const int x0 = static_cast<int>(std::floor(r.left / m_cell));
	const int y0 = static_cast<int>(std::floor(r.top / m_cell));
	const int x1 = static_cast<int>(std::floor((r.left + r.width - 0.001f) / m_cell));
	const int y1 = static_cast<int>(std::floor((r.top + r.height - 0.001f) / m_cell));

	for (int cy = y0; cy <= y1; ++cy)
		for (int cx = x0; cx <= x1; ++cx)
			if (solidAtCell(cx, cy)) return true;
	return false;
}

namespace
{
	// Чётно-нечётное правило: центр ячейки внутри полигона?
	bool pointInPolygon(const std::vector<sf::Vector2f>& poly, const sf::Vector2f& p)
	{
		bool inside = false;
		const std::size_t n = poly.size();
		for (std::size_t i = 0, j = n - 1; i < n; j = i++)
		{
			const sf::Vector2f& a = poly[i];
			const sf::Vector2f& b = poly[j];
			if ((a.y > p.y) != (b.y > p.y))
			{
				const float t = (p.y - a.y) / (b.y - a.y);
				if (p.x < a.x + t * (b.x - a.x)) inside = !inside;
			}
		}
		return inside;
	}
}
// Помечает как сплошные все клетки сетки, которые пересекает прямоугольник
void SolidGrid::addRect(const sf::FloatRect& r)
{
	const int x0 = static_cast<int>(std::floor(r.left / m_cell));
	const int y0 = static_cast<int>(std::floor(r.top / m_cell));
	const int x1 = static_cast<int>(std::floor((r.left + r.width - 0.001f) / m_cell));
	const int y1 = static_cast<int>(std::floor((r.top + r.height - 0.001f) / m_cell));

	for (int cy = y0; cy <= y1; ++cy)
		for (int cx = x0; cx <= x1; ++cx)
			markCell(cx, cy);
}

// Помечает как сплошные клетки, покрытые произвольным многоугольником
void SolidGrid::addPolygon(const std::vector<sf::Vector2f>& points)
{
	if (points.size() < 3) return;

	sf::Vector2f mn = points[0], mx = points[0];
	for (const auto& p : points)
	{
		mn.x = std::min(mn.x, p.x); mn.y = std::min(mn.y, p.y);
		mx.x = std::max(mx.x, p.x); mx.y = std::max(mx.y, p.y);
	}

	const int x0 = static_cast<int>(std::floor(mn.x / m_cell));
	const int y0 = static_cast<int>(std::floor(mn.y / m_cell));
	const int x1 = static_cast<int>(std::floor(mx.x / m_cell));
	const int y1 = static_cast<int>(std::floor(mx.y / m_cell));

	// Ячейка занята, если её центр внутри полигона
	for (int cy = y0; cy <= y1; ++cy)
		for (int cx = x0; cx <= x1; ++cx)
		{
			const sf::Vector2f center((cx + 0.5f) * m_cell, (cy + 0.5f) * m_cell);
			if (pointInPolygon(points, center)) markCell(cx, cy);
		}

	// Рёбра: чтобы тонкие стены не «проскакивали» между центрами ячеек
	const float step = m_cell * 0.4f;
	for (std::size_t i = 0; i < points.size(); ++i)
	{
		const sf::Vector2f& a = points[i];
		const sf::Vector2f& b = points[(i + 1) % points.size()];
		const float len = std::hypot(b.x - a.x, b.y - a.y);
		const int samples = std::max(1, static_cast<int>(len / step));
		for (int s = 0; s <= samples; ++s)
		{
			const float t = static_cast<float>(s) / samples;
			markCell(static_cast<int>(std::floor((a.x + (b.x - a.x) * t) / m_cell)),
				static_cast<int>(std::floor((a.y + (b.y - a.y) * t) / m_cell)));
		}
	}
}

// Помечает как сплошные только клетки вдоль самих линий, без заливки внутренности
void SolidGrid::addPolyline(const std::vector<sf::Vector2f>& points)
{
	// Полилиния — сплошная зона только вдоль самих линий,
	// без «внутренности»: тонкие стены, заборы, гребёнки
	if (points.size() < 2) return;

	const float step = m_cell * 0.4f;

	for (std::size_t i = 0; i + 1 < points.size(); ++i)
	{
		const sf::Vector2f& a = points[i];
		const sf::Vector2f& b = points[i + 1];

		const float len = std::hypot(b.x - a.x, b.y - a.y);
		const int samples = std::max(1, static_cast<int>(len / step));

		for (int s = 0; s <= samples; ++s)
		{
			const float t = static_cast<float>(s) / samples;
			markCell(static_cast<int>(std::floor((a.x + (b.x - a.x) * t) / m_cell)),
				static_cast<int>(std::floor((a.y + (b.y - a.y) * t) / m_cell)));
		}
	}
}

void SolidGrid::debugDraw(sf::RenderTarget& target) const
{
	sf::RectangleShape shape({ static_cast<float>(m_cell), static_cast<float>(m_cell) });
	shape.setFillColor(sf::Color(255, 0, 0, 70));
	for (unsigned cy = 0; cy < m_rows; ++cy)
		for (unsigned cx = 0; cx < m_cols; ++cx)
			if (m_solid[static_cast<std::size_t>(cy) * m_cols + cx])
			{
				shape.setPosition({ cx * static_cast<float>(m_cell), cy * static_cast<float>(m_cell) });
				target.draw(shape);
			}
}


