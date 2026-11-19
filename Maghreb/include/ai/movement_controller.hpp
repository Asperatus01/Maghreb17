// ai/movement_controller.hpp
#pragma once
#include <SFML/Graphics.hpp>
#include "direction.hpp"

class Character;
class Entity;
class CollisionChecker;

class MovementController {
public:
	MovementController() = default;

	void update(Character& character, sf::Time const dt);

	// Ручное управление (для ИИ или скриптов).
	// Direction::Nothing — снять ручную команду.
	void setCommandDirection(Direction dir);

	Direction getDirection() const { return m_direction; }
	void setDirection(Direction dir) { m_direction = dir; }
	bool isMoving() const { return m_isMoving; }

	// Вызывается один раз после загрузки уровня: контроллер запоминает,
	// где лежит общий чекер столкновений уровня
	void setCollisionChecker(CollisionChecker& checker);

	// Последнее препятствие, в которое упёрлись при tryMove
	Entity* getObstacle() const { return m_lastObstacle; }

private:
	static sf::Vector2f dirToVector(Direction dir);
	void applyDirection(const sf::Vector2f& offset); // направление по преобладающей оси

	Direction m_direction = Direction::Down;  // куда смотрит персонаж — актуально всегда
	Direction m_commandDir = Direction::Nothing; // команда ИИ/скрипта, живёт до явного снятия
	bool      m_isMoving = false;

	CollisionChecker* m_checker = nullptr;   // не владеем — чекер один на уровень
	Entity* m_lastObstacle = nullptr;        // не владеем — сущность живёт в AssetSetter
};
