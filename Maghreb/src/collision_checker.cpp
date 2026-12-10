#include "main/collision_checker.hpp"
#include "main/shared_context.hpp"   
#include "entities/entity.hpp"
#include "entities/character.hpp"
#include "entities/player.hpp"
#include "loader/tile_manager.hpp"
#include "main/asset_setter.hpp"
#include "main/collision_grid.hpp"
#include "entities/enemy.hpp"
#include <cmath>
#include <algorithm>
#include <iostream>

namespace
{
	int cellOf(float v, unsigned cell)
	{
		return static_cast<int>(std::floor(v / static_cast<float>(cell)));
	}
}

CollisionChecker::CollisionChecker(SharedContext& context)
	: m_context(context)
{
	std::cerr << "[CollisionChecker] created\n";
}

CollisionChecker::~CollisionChecker()
{
	std::cerr << "[CollisionChecker] destroyed\n";
}

// Функция синхронизует размеры и подгоняет под них две сетки: статическую и динамическую
void CollisionChecker::ensureGrid()
{
	TileManager* tm = m_context.m_tileManagerPtr;
	if (!tm || tm->getSize().x == 0)
	{
		m_cols = 0;
		m_rows = 0;
	}
	else
	{
		m_cols = tm->getSize().x;
		m_rows = tm->getSize().y;
		m_cellSize = tm->getTileSize().x; // квадратные тайлы
	}

	// Приводим ОБЕ сетки к актуальным размерам
	const std::size_t need = static_cast<std::size_t>(m_cols) * m_rows;
	if (m_staticCells.size() != need)
		m_staticCells.assign(need, {});
	if (m_dynamicCells.size() != need)
		m_dynamicCells.assign(need, {});
}

// Записываем в ячейки сетки указатели на сущность, которые она пересекает
void CollisionChecker::markEntity(Entity* e, std::vector<std::vector<Entity*>>& cells)
{
	if (!e || !e->getCollision())
		return;

	const sf::FloatRect z = e->getWorldCoordSolid();
	const int cellSize = static_cast<int>(m_cellSize);

	int x0 = cellOf(z.left, m_cellSize);
	int y0 = cellOf(z.top, m_cellSize);
	int x1 = cellOf(z.left + z.width - 0.001f, m_cellSize);
	int y1 = cellOf(z.top + z.height - 0.001f, m_cellSize);

	x0 = std::max(0, x0);
	y0 = std::max(0, y0);
	x1 = std::min(static_cast<int>(m_cols) - 1, x1);
	y1 = std::min(static_cast<int>(m_rows) - 1, y1);

	for (int cy = y0; cy <= y1; ++cy)
		for (int cx = x0; cx <= x1; ++cx)
			cells[static_cast<std::size_t>(cy) * m_cols + cx].push_back(e);
}

// Записывает в статическую сетку объекты (элементы ландшафта и архитектуры, неподвижные объекты)
void CollisionChecker::markTilesBlock(const std::vector<Entity*>& entityVect)
{
	ensureGrid();
	if (!m_cols)
		return;

	m_staticCells.assign(m_cols * m_rows, {});

	for (Entity* e : entityVect)
		markEntity(e, m_staticCells);
}

//  Перестраивает динамическую сетку карманов: стирает её и заново раскладывает 
//  туда всех движущихся участников — монстров, NPC и игрока. 
void CollisionChecker::markTiles()
{
	ensureGrid();
	if (!m_cols)
		return;

	m_dynamicCells.assign(m_cols * m_rows, {});

	if (AssetSetter* as = m_context.m_assetSetterPtr)
	{
		for (const auto& e : as->m_monsters)
			markEntity(e.get(), m_dynamicCells);
		for (const auto& e : as->m_npc)
			markEntity(e.get(), m_dynamicCells);
	}

	// Игрок живёт отдельно от списков, но занятость свои клетки занимает
	if (m_context.m_playerPtr)
		markEntity(m_context.m_playerPtr, m_dynamicCells);
}

// Ищем первую сущность, пересекающуюся с пробным прямоугольником
Entity* CollisionChecker::checkZone(const sf::FloatRect& probe, const Entity* skip)
{
	if (!m_cols || !m_rows)
		return nullptr;

	auto scan = [&](const std::vector<std::vector<Entity*>>& cells) -> Entity*
	{
		int x0 = std::max(0, cellOf(probe.left, m_cellSize));
		int y0 = std::max(0, cellOf(probe.top, m_cellSize));
		int x1 = std::min(static_cast<int>(m_cols) - 1,
			cellOf(probe.left + probe.width - 0.001f, m_cellSize));
		int y1 = std::min(static_cast<int>(m_rows) - 1,
			cellOf(probe.top + probe.height - 0.001f, m_cellSize));

		// Защита от дубликатов: одна сущность может занимать несколько ячеек
		std::vector<Entity*> seen;

		for (int cy = y0; cy <= y1; ++cy)
			for (int cx = x0; cx <= x1; ++cx)
				for (Entity* e : cells[static_cast<std::size_t>(cy) * m_cols + cx])
				{
					if (!e || e == skip || !e->getCollision())
						continue;
					if (std::find(seen.begin(), seen.end(), e) != seen.end())
						continue;

					if (probe.intersects(e->getWorldCoordSolid()))
						return e;

					seen.push_back(e);
				}
		return nullptr;
	};

	if (Entity* e = scan(m_staticCells))
		return e;
	return scan(m_dynamicCells);
}

// Проверяет, попадает ли пробный прямоугольник в сплошные тайлы карты
bool CollisionChecker::isSolidZone(const sf::FloatRect& probe) const
{
	TileManager* tm = m_context.m_tileManagerPtr;
	if (!tm || tm->getSize().x == 0)
		return false;

	return tm->getCurrentLevel().getSolidGrid().isSolidRect(probe);
}

Entity* CollisionChecker::checkEntity(Character& entity, const std::vector<Entity*>& target)
{
	const sf::FloatRect zone = entity.getWorldCoordSolid();

	for (Entity* e : target)
	{
		if (!e || e == &entity || !e->getCollision())
			continue;

		if (zone.intersects(e->getWorldCoordSolid()))
			return e;
	}
	return nullptr;
}

bool CollisionChecker::checkPlayer(Character& entity)
{
	Player* player = m_context.m_playerPtr;
	if (!player)
		return false;

	return entity.getWorldCoordSolid().intersects(player->getWorldCoordSolid());
}

bool CollisionChecker::isInsideWorld(Character& entity)
{
	TileManager* tm = m_context.m_tileManagerPtr;
	if (!tm || tm->getSize().x == 0)
		return true; // карты нет — нечего проверять

	const auto tc = tm->getSize();
	const auto ts = tm->getTileSize();
	const sf::FloatRect world(0.f, 0.f,
		static_cast<float>(tc.x) * ts.x,
		static_cast<float>(tc.y) * ts.y);

	return world.intersects(entity.getWorldCoordSolid());
}
