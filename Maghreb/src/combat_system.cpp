#include "ai/combat_system.hpp"
#include <cmath>
#include <iostream>

CombatSystem::CombatSystem() {
	std::cerr << "[Stub] CombatSystem created\n";
}

sf::FloatRect CombatSystem::computeAttackZone(const Character& /*attacker*/) {
	return {};
}

int CombatSystem::checkHits(const Character& /*attacker*/, const std::vector<Entity*>& /*targets*/) {
	return -1;
}

int CombatSystem::calculateDamage(int attack, int defense, bool offBalance) {
	int damage = offBalance ? attack * 5 - defense : attack - defense;
	return damage > 0 ? damage : 0;
}

bool CombatSystem::canParry(const Character& /*defender*/, const Character& /*attacker*/) {
	return false; // Заглушка
}

Direction CombatSystem::getOppositeDirection(Direction dir) {
	switch (dir) {
	case Direction::Up:        return Direction::Down;
	case Direction::Down:      return Direction::Up;
	case Direction::Left:      return Direction::Right;
	case Direction::Right:     return Direction::Left;
	case Direction::UpLeft:    return Direction::DownRight;
	case Direction::UpRight:   return Direction::DownLeft;
	case Direction::DownLeft:  return Direction::UpRight;
	case Direction::DownRight: return Direction::UpLeft;
	default:                   return Direction::Nothing;
	}
}


float CombatSystem::getAngle(float y, float x) {
	float angle = std::atan2(y, x) * 180.0f / 3.14159265358979f;
	angle = angle + std::ceil(-angle / 360.0f) * 360.0f;
	return angle;
}

Direction CombatSystem::getDirectionByAngle(float angle) {
	if (angle >= 0.f && angle < 22.5f)  return Direction::Right;
	else if (angle < 67.5f)               return Direction::DownRight;
	else if (angle < 112.5f)              return Direction::Down;
	else if (angle < 157.5f)              return Direction::DownLeft;
	else if (angle < 202.5f)              return Direction::Left;
	else if (angle < 247.5f)              return Direction::UpLeft;
	else if (angle < 292.5f)              return Direction::Up;
	else if (angle < 337.5f)              return Direction::UpRight;
	else                                  return Direction::Right;
}

