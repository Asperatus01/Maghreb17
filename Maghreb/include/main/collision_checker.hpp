#pragma once
#include <vector>
#include <SFML/Graphics.hpp>

class Entity;
class Character;
class SharedContext;

class CollisionChecker
{
public:
	explicit CollisionChecker(SharedContext& context);
	~CollisionChecker();

	// Пометить сплошные зоны статических сущностей (ландшафт, объекты).
	// Вызывается один раз после загрузки уровня и спавна.
	void markTilesBlock(const std::vector<Entity*>& entityVect);

	// Обновить занятость динамических сущностей (монстры, NPC, игрок).
	// Вызывается раз в кадр, ДО обновления движения.
	void markTiles();

	// Первая сущность из target, чья сплошная зона пересекает зону entity
	Entity* checkEntity(Character& entity, const std::vector<Entity*>& target);

	// Пересекается ли зона entity с зоной игрока
	bool checkPlayer(Character& entity);

	// Для tryMove: первое препятствие-сущность, пересекающее пробный прямоугольник
	Entity* checkZone(const sf::FloatRect& probe, const Entity* skip);

	// Для tryMove: сплошная ли карта под прямоугольником (стены из SolidGrid)
	bool isSolidZone(const sf::FloatRect& probe) const;

	// Пересекает ли сущность границы мира (возвращает true, если в пределах)
	bool isInsideWorld(Character& entity);

private:
	void ensureGrid();
	void markEntity(Entity* e, std::vector<std::vector<Entity*>>& cells);

	SharedContext& m_context;

	std::size_t m_cols = 0, m_rows = 0;
	unsigned m_cellSize = 0;

	std::vector<std::vector<Entity*>> m_staticCells;  // ландшафт, объекты
	std::vector<std::vector<Entity*>> m_dynamicCells; // монстры, NPC, игрок
};

