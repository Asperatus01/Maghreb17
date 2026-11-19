#include <iostream>
#include <algorithm>
#include <filesystem>
#include <tmxlite/Layer.hpp> 
#include "loader/tile_manager.hpp"

namespace
{
	// Поиск свойства по имени: у tmx::Object только вектор свойств,
	// готовых "getProperty" в tmxlite нет
	bool getObjectProp(const tmx::Object& obj, const std::string& name, std::string& out)
	{
		for (const auto& p : obj.getProperties())
		{
			if (p.getName() == name)
			{
				out = p.getStringValue();
				return true;
			}
		}
		return false;
	}
}

bool Level::load(const std::string& path)
{
	if (!m_map.load(path))
	{
		std::cerr << "Не удалось загрузить карту: " << path << "\n";
		return false;
	}

	const std::filesystem::path baseDir = std::filesystem::path(path).parent_path();

	auto resolveImagePath = [&](const std::string& rawPath) -> std::filesystem::path
	{
		const std::filesystem::path candidate = baseDir / rawPath;
		if (std::filesystem::exists(candidate))
			return candidate;
		return baseDir / std::filesystem::path(rawPath).filename();
	};

	const auto& tilesets = m_map.getTilesets();
	const auto mapSize = m_map.getTileCount();
	const auto tileSize = m_map.getTileSize();


	const tmx::Vector2u ts = m_map.getTileSize();
	m_tileSize = sf::Vector2u(ts.x, ts.y);

	for (const auto& layerPtr : m_map.getLayers())
	{
		if (layerPtr->getType() != tmx::Layer::Type::Tile)
			continue;

		const auto& tileLayer = layerPtr->getLayerAs<tmx::TileLayer>();
		const auto& tiles = tileLayer.getTiles();

		for (const auto& ts : tilesets)
		{
			auto layerDraw = std::make_unique<LayerDraw>();

			const std::filesystem::path imagePath = resolveImagePath(ts.getImagePath());
			if (!layerDraw->texture.loadFromFile(imagePath.string()))
			{
				std::cerr << "Не удалось загрузить текстуру тайлсета: "
					<< imagePath.string() << "\n";
				return false;
			}
	
		
			layerDraw->vertices.setPrimitiveType(sf::Quads);

			const auto tsSize = ts.getTileSize();
			const auto columns = ts.getColumnCount();

            for (std::size_t i = 0; i < tiles.size(); ++i)
			{
				const auto& tile = tiles[i];

				if (tile.ID == 0 ||
					tile.ID < ts.getFirstGID() ||
					tile.ID >= ts.getFirstGID() + ts.getTileCount())
				{
					continue;
				}

				const std::uint32_t tileIndex = tile.ID - ts.getFirstGID();
				const float tx = static_cast<float>((tileIndex % columns) * tsSize.x);
				const float ty = static_cast<float>((tileIndex / columns) * tsSize.y);

				const float x = static_cast<float>((i % mapSize.x) * tileSize.x);
				const float y = static_cast<float>((i / mapSize.x) * tileSize.y);

				// Пиксельные координаты (SFML сам нормализует)
				float u0 = tx;
				float v0 = ty;
				float u1 = tx + tsSize.x;
				float v1 = ty + tsSize.y;

				const bool flipX = (tile.flipFlags & tmx::TileLayer::FlipFlag::Horizontal) != 0;
				const bool flipY = (tile.flipFlags & tmx::TileLayer::FlipFlag::Vertical) != 0;
				if (flipX) std::swap(u0, u1);
				if (flipY) std::swap(v0, v1);

				sf::Vertex quad[4];
				quad[0].position = sf::Vector2f(x, y);
				quad[0].texCoords = sf::Vector2f(u0, v0);
				quad[1].position = sf::Vector2f(x + tileSize.x, y);
				quad[1].texCoords = sf::Vector2f(u1, v0);
				quad[2].position = sf::Vector2f(x + tileSize.x, y + tileSize.y);
				quad[2].texCoords = sf::Vector2f(u1, v1);
				quad[3].position = sf::Vector2f(x, y + tileSize.y);
				quad[3].texCoords = sf::Vector2f(u0, v1);

				layerDraw->vertices.append(quad[0]);
				layerDraw->vertices.append(quad[1]);
				layerDraw->vertices.append(quad[2]);
				layerDraw->vertices.append(quad[3]);
			}

			m_layers.push_back(std::move(layerDraw));
		}
	}

	buildCollision();

	return true;
}

// Собираем все сплошные зоны из карты Tiled
void Level::buildCollision()
{
	const auto mapSize = m_map.getTileCount();
	m_solid.init(mapSize.x, mapSize.y, m_map.getTileSize().x);

	for (const auto& layerPtr : m_map.getLayers())
	{
		if (layerPtr->getType() != tmx::Layer::Type::Object)
			continue;

		const auto& objGroup = layerPtr->getLayerAs<tmx::ObjectGroup>();

		for (const auto& obj : objGroup.getObjects())
		{
			// "type" лежит в поле объекта (как в редакторе); fallback — свойство
			std::string type = obj.getType();
			std::string propValue;
			if (type.empty() && getObjectProp(obj, "type", propValue))
				type = propValue;

			if (type == "wall")
			{
				switch (obj.getShape())
				{
				case tmx::Object::Shape::Rectangle:
				{
					const tmx::FloatRect bb = obj.getAABB();
					m_solid.addRect(sf::FloatRect(bb.left, bb.top, bb.width, bb.height));
					break;
				}
				case tmx::Object::Shape::Polygon:
				case tmx::Object::Shape::Polyline:
				{
					const tmx::Vector2f pos = obj.getPosition();
					std::vector<sf::Vector2f> pts;
					pts.reserve(obj.getPoints().size());
					for (const auto& p : obj.getPoints())
						pts.emplace_back(pos.x + p.x, pos.y + p.y);

					if (obj.getShape() == tmx::Object::Shape::Polygon)
						m_solid.addPolygon(pts);
					else
						m_solid.addPolyline(pts);
					break;
				}
				case tmx::Object::Shape::Ellipse:
				{
					const tmx::FloatRect bb = obj.getAABB();
					m_solid.addRect(sf::FloatRect(bb.left, bb.top, bb.width, bb.height));
					break;
				}
				default:
					break; // Point/Text в стены не превращаем
				}
			}
			else if (!type.empty())
			{
				// Прочие типы — интерактивные зоны (порталы и т.п.)
				TriggerZone t;
				t.type = type;

				std::string value;
				if (getObjectProp(obj, "value", value))
					t.value = value;

				const tmx::FloatRect bb = obj.getAABB();
				t.zone = sf::FloatRect(bb.left, bb.top, bb.width, bb.height);
				m_triggers.push_back(std::move(t));
			}
		}
	}
}

void Level::draw(sf::RenderTarget& target) const
{
	for (const auto& layerDraw : m_layers)
	{
		sf::RenderStates states;
		states.texture = &layerDraw->texture;
		target.draw(layerDraw->vertices, states);
	}
}

sf::Vector2u Level::getTileSize() const
{
	// m_map — это твой tmx::Map из tmxlite. Если поле называется иначе — подставь имя.
	const auto ts = m_map.getTileSize();
	return sf::Vector2u(static_cast<unsigned int>(ts.x),
		static_cast<unsigned int>(ts.y));
}

sf::Vector2u Level::getTileCount() const
{
	const auto tc = m_map.getTileCount();
	return sf::Vector2u(static_cast<unsigned int>(tc.x),
		static_cast<unsigned int>(tc.y));
}

///////////////////////// TileManager ////////////////////////////////////
bool TileManager::loadLevel(std::size_t index, const std::string& path)
{
	if (m_levels.size() <= index)
	{
		m_levels.resize(index + 1);
	}

	auto level = std::make_unique<Level>();
	if (!level->load(path))
	{
		return false;
	}

	m_levels[index] = std::move(level);
	std::cout << "Уровень " << index << " загружен.\n";
	return true;
}

void TileManager::activate(std::size_t index)
{
	if (index < m_levels.size() && m_levels[index])
	{
		m_active = index;
	}
}

tmx::Vector2u TileManager::getSize() const
{
	if (m_active < m_levels.size() && m_levels[m_active])
	{
		// Используем публичный геттер у Level вместо прямого доступа к m_map
		return m_levels[m_active]->getSize();
	}
	return tmx::Vector2u{ 0, 0 };
}

sf::Vector2u TileManager::getTileSize() const
{
	if (m_active < m_levels.size() && m_levels[m_active])
	{
		return m_levels[m_active]->getTileSize();
	}
	return { 0u, 0u };
}


const Level& TileManager::getCurrentLevel() const
{
	if (m_active >= m_levels.size())
		throw std::out_of_range("Нет активного уровня");

	// m_levels[m_active] — это unique_ptr<Level>
	// *m_levels[...] — разыменовывает указатель и даёт ссылку на Level
	return *m_levels[m_active];
}

const SolidGrid& TileManager::getSolidGrid() const
{
	return getCurrentLevel().getSolidGrid();
}
const std::vector<TriggerZone>& TileManager::getTriggers() const
{
	return getCurrentLevel().getTriggers();
}

void TileManager::draw(sf::RenderTarget& target) const
{
	if (m_active < m_levels.size() && m_levels[m_active])
	{
		m_levels[m_active]->draw(target);
	}
}

void TileManager::drawSolidDebug(sf::RenderTarget& target) const
{
	if (m_active < m_levels.size() && m_levels[m_active])
	{
		m_levels[m_active]->getSolidGrid().debugDraw(target);
	}
}
