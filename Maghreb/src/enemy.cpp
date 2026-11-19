#include "entities/enemy.hpp"
#include <iostream>

Enemy::Enemy(SharedContext& context)
	: Character(context)
{
	std::cerr << "[Stub] Enemy created\n";
	m_type = EntityType::type_monster;
}

AiController& Enemy::getAi() { return m_ai; }
LootSystem& Enemy::getLoot() { return m_loot; }

std::string Enemy::attackAnimKey() const {
	// Дальний и ближний бой — разные анимации, рейтинг один
	return m_attackKind == AttackKind::Ranged
		? "STUB" // ЗАГЛУШКА — заменить реальным ключом
		: "att";
}

void Enemy::update(sf::Time const dt) {
	m_ai.update(*this, dt);
	Character::update(dt);
}
