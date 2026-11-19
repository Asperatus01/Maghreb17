#pragma once
#include <vector>
#include <SFML/Graphics.hpp>

// Сетка занятости статической геометрии мира.
// Строится один раз при загрузке уровня из объектов с type = wall.
class SolidGrid
{
public:
	void init(unsigned tilesX, unsigned tilesY, unsigned tileSize);

	void addRect(const sf::FloatRect& r);
	void addPolygon(const std::vector<sf::Vector2f>& points);
	void addPolyline(const std::vector<sf::Vector2f>& points); // тонкие стены

	bool isSolidPoint(sf::Vector2f p) const;
	bool isSolidRect(const sf::FloatRect& r) const;

	void debugDraw(sf::RenderTarget& target) const; // красные клетки, временно

private:
	void markCell(int cx, int cy);
	bool solidAtCell(int cx, int cy) const;

	unsigned m_cell = 0;
	unsigned m_cols = 0, m_rows = 0;
	std::vector<bool> m_solid;
};

