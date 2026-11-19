#pragma once

#include <SFML/System.hpp>
#include <random>
#include "direction.hpp"

class Enemy;
class SharedContext;

class AiController {
public:
	enum class Behavior {
		Idle,       // стоим, ничего не делаем
		Wander,     // блуждание: случайные отрезки движения с паузами
		Chase,      // погоня за игроком (заготовка)
		Attack,     // бой вплотную (заготовка)
		ReturnHome, // возврат к точке спавна (заготовка)
		Flee        // бегство (заготовка)
	};

	AiController();

	void update(Enemy& enemy, sf::Time const dt);

	void setBehavior(Behavior behavior);
	Behavior getBehavior() const;

	void setDetectDistance(int dist);
	void setAttackDistance(int dist);

private:
	Behavior m_behavior = Behavior::Idle;
	int m_detectDistance = 16;
	int m_attackDistance = 1;

	void decideBehavior(Enemy& enemy);
	void executeWander(Enemy& enemy, sf::Time const dt);
	void executeChase(Enemy& enemy);
	void executeAttack(Enemy& enemy);
	void executeReturn(Enemy& enemy);

	// Состояние блуждания
	Direction m_wanderDir = Direction::Nothing;
	sf::Time  m_moveTimer = sf::Time::Zero;
	sf::Time  m_pauseTimer = sf::Time::Zero;
	std::mt19937 m_rng{ std::random_device{}() };
};
