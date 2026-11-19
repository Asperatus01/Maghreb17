// ai/movement_controller.cpp
#include "ai/movement_controller.hpp"
#include "entities/character.hpp"
#include "main/collision_checker.hpp"
#include "entities/entity.hpp"
#include <cmath>

void MovementController::setCollisionChecker(CollisionChecker& checker)
{
	m_checker = &checker;
}

void MovementController::update(Character& character, sf::Time const dt) {
	sf::Vector2f offset(0.f, 0.f);

	if (m_commandDir != Direction::Nothing)
		offset = dirToVector(m_commandDir);

	m_isMoving = (offset.x != 0.f || offset.y == 0.f && offset.x != 0.f); // как было
	m_isMoving = (offset.x != 0.f || offset.y != 0.f);

	if (m_isMoving) {
		const float len = std::sqrt(offset.x * offset.x + offset.y * offset.y);
		offset /= len;

		const float speed = character.getStats().m_speed;

		// было: character.move(offset * speed * dt.asSeconds());
		// стало: движение со скольжением и проверкой преп€тствий
		if (m_checker)
			character.tryMove(offset * speed * dt.asSeconds(), *m_checker, &m_lastObstacle);
		else
			character.move(offset * speed * dt.asSeconds()); // на случай, если забыли раздать чекер

		if (m_commandDir != Direction::Nothing)
			m_direction = m_commandDir;
		else
			applyDirection(offset);
	}
}

void MovementController::setCommandDirection(Direction dir) {
	m_commandDir = dir;
	// поворот на месте: команда пришла Ч лицо обновилось сразу,
	// даже если движение ещЄ не началось
	if (dir != Direction::Nothing) {
		m_direction = dir;
	}
}

void MovementController::applyDirection(const sf::Vector2f& offset) {
	// направление берЄм по преобладающей оси:
	// при диагонали вправо-вверх будет Right, а не Ђсеверо-востокї,
	// которого в четырЄх направлени€х нет
	if (std::abs(offset.x) > std::abs(offset.y))
		m_direction = offset.x > 0.f ? Direction::Right : Direction::Left;
	else
		m_direction = offset.y > 0.f ? Direction::Down : Direction::Up;
}

sf::Vector2f MovementController::dirToVector(Direction dir) {
	switch (dir) {
	case Direction::Up:        return { 0.f, -1.f };
	case Direction::Down:      return { 0.f,  1.f };
	case Direction::Left:      return { -1.f,  0.f };
	case Direction::Right:     return { 1.f,  0.f };
	case Direction::UpLeft:    return { -1.f, -1.f };
	case Direction::UpRight:   return { 1.f, -1.f };
	case Direction::DownLeft:  return { -1.f,  1.f };
	case Direction::DownRight: return { 1.f,  1.f };
	default:                   return { 0.f,  0.f };
	}
}


