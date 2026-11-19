#pragma once

#include <SFML/Graphics.hpp>

// Подключаем все нужные части tmxlite
#include <tmxlite/Map.hpp>
#include <tmxlite/Layer.hpp>      // Обязательно: здесь определено FlipFlag
#include <tmxlite/TileLayer.hpp>  // Обязательно: здесь определён TileLayer

#include <vector>
#include <string>
#include <memory>

#include "main/collision_grid.hpp"

struct TriggerZone
{
	sf::FloatRect zone;
	std::string type;   // "portal", "lever" и т.п.
	std::string value;  // параметры, например номер целевого уровня
};

class Level
{
public:
	bool load(const std::string& path);
	void draw(sf::RenderTarget& target) const;

	// Геттер размера карты
	tmx::Vector2u getSize() const
	{
		return m_map.getTileCount();
	}
 
	sf::Vector2u getTileSize() const;   // размер тайла в пикселях
	sf::Vector2u getTileCount() const;  // размер карты в тайлах

	const SolidGrid& getSolidGrid() const { return m_solid; }
	const std::vector<TriggerZone>& getTriggers() const { return m_triggers; }
	
private:
	struct LayerDraw
	{
		sf::Texture texture;
		sf::VertexArray vertices;
	};

	void buildCollision();

	SolidGrid m_solid;
	std::vector<TriggerZone> m_triggers;

	tmx::Map m_map;
	std::vector<std::unique_ptr<LayerDraw>> m_layers;

	sf::Vector2u m_tileSize;
};

class TileManager
{
public:
	bool loadLevel(std::size_t index, const std::string& path);
	void activate(std::size_t index);
	tmx::Vector2u getSize() const;
	void draw(sf::RenderTarget& target) const;
	const Level& getCurrentLevel() const;

	// Коллизии
	const SolidGrid& getSolidGrid() const;
	const std::vector<TriggerZone>& getTriggers() const;
	void drawSolidDebug(sf::RenderTarget& target) const; // Временно, для отладки

	// Размер тайла активного уровня в пикселях.
	// Если уровень не загружен — {0, 0}
	sf::Vector2u getTileSize() const;


private:
	std::vector<std::unique_ptr<Level>> m_levels;
	std::size_t m_active = 0;
};
