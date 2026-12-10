#include "ai/ai_controller.hpp"
#include "entities/enemy.hpp"
#include "entities/character.hpp"
#include <random>

AiController::AiController() {
	// ВРЕМЕННО: чтобы скелет сразу пошёл гулять по полигону.
	// Позже поведение будет ставить спавн (мелкие — Wander, элитные — что-то ещё).
	//m_behavior = Behavior::Wander;
}

void AiController::setBehavior(Behavior behavior) {
	if (behavior == m_behavior) return;

	m_behavior = behavior;
	// новое поведение — с чистого листа
	m_wanderDir = Direction::Nothing;
	m_moveTimer = sf::Time::Zero;
	m_pauseTimer = sf::Time::Zero;
}

AiController::Behavior AiController::getBehavior() const { return m_behavior; }

void AiController::setDetectDistance(int dist) { m_detectDistance = dist; }
void AiController::setAttackDistance(int dist) { m_attackDistance = dist; }

void AiController::update(Enemy& enemy, sf::Time const dt) {
	decideBehavior(enemy);

	switch (m_behavior) {
	case Behavior::Wander:      executeWander(enemy, dt); break;
	case Behavior::Chase:       executeChase(enemy); break;
	case Behavior::Attack:      executeAttack(enemy); break;
	case Behavior::ReturnHome:  executeReturn(enemy); break;
	case Behavior::Idle:
	default:
		enemy.setCommandDirection(Direction::Nothing);
		break;
	}
}

void AiController::decideBehavior(Enemy& enemy) {
	// Заглушка: когда появится поиск игрока, здесь будет выбор поведения
}

namespace {
	Direction pickDir(std::mt19937& rng) {
		static const Direction dirs[4] = {
			Direction::Up, Direction::Down, Direction::Left, Direction::Right
		};
		std::uniform_int_distribution<int> d(0, 3);
		return dirs[d(rng)];
	}
}

void AiController::executeWander(Enemy& enemy, sf::Time const dt) {
	// Пауза: стоим и ждём
	if (m_pauseTimer > sf::Time::Zero) {
		m_pauseTimer -= dt;
		enemy.setCommandDirection(Direction::Nothing);
		return;
	}

	// Отрезок движения: идём в выбранном направлении
	if (m_moveTimer > sf::Time::Zero) {
		m_moveTimer -= dt;
		enemy.setCommandDirection(m_wanderDir);
		return;
	}

	// Оба таймера на нуле — старый отрезок доиграл, выбираем следующий
	std::uniform_real_distribution<float> pauseDist(0.6f, 1.6f);
	std::uniform_real_distribution<float> walkDist(1.0f, 2.0f);
	m_pauseTimer = sf::seconds(pauseDist(m_rng));
	m_moveTimer = sf::seconds(walkDist(m_rng));
	m_wanderDir = pickDir(m_rng);

	enemy.setCommandDirection(Direction::Nothing); // этот кадр — передышка
}

void AiController::executeChase(Enemy& enemy) {
	// Заглушка: появится, когда будет поиск игрока
	enemy.setCommandDirection(Direction::Nothing);
}

void AiController::executeAttack(Enemy& enemy) {
	// Заглушка
	enemy.setCommandDirection(Direction::Nothing);
}

void AiController::executeReturn(Enemy& enemy) {
	// Заглушка: вернётся сюда m_startTileRow/Col из Enemy
	enemy.setCommandDirection(Direction::Nothing);
}
