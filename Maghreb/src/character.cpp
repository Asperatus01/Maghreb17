#include "entities/character.hpp"
#include "registry/item_registry.hpp"
#include "objects/item_entity.hpp"
#include "main/collision_checker.hpp"
#include <iostream>
#include <memory>
#include <algorithm>

namespace {
	// Классический кап сопротивлений Diablo
	constexpr int kMaxResist = 75;
}

// Карта одна на все персонажи
const std::unordered_map<Character::AS, std::string> Character::s_stateToAnim = {
	{ AS::AttackingPose, "sap"    },
	{ AS::Movement,      "wap"    },
	{ AS::PeacefulWalk,  "walk"   },
	{ AS::Attacking,     "att"    },
	{ AS::Healing,       "qma"   },
	{ AS::Guarding,      "guard"  },
	{ AS::TakeDamage,    "harm"   },
	{ AS::Nothing,       "stand"  },
	{ AS::Dying,         "death"  },
	{ AS::Resurrection,  "resur"  },
};

// Единая точка выбора ключа для playState наследников:
// имя из s_stateToAnim, атака подменяется видом атаки
std::string Character::getAnimationKeyForState(AnimationState state) const {
	auto it = s_stateToAnim.find(state);
	if (it == s_stateToAnim.end()) {
		return {}; // состояние не найдено — ничего не проигрываем
	}

	// Для атаки вместо базового ключа берём актуальный вид атаки
	if (state == AnimationState::Attacking) {
		return attackAnimKey();
	}

	return it->second;
}


Character::Character(SharedContext& context)
	: Entity(context), m_context(context)
{
	m_type = EntityType::type_monster; // по умолчанию монстр; Player переопределит в своём конструкторе
}

Character::~Character() = default; // вот здесь компилятор видит ItemEntity целиком

StatsComponent& Character::getStats() { return m_stats; }
Equipment& Character::getEquipment() { return m_equipment; }
MovementController& Character::getMovement() { return m_movement; }

// Расчёт атаки с оружием (без баффов)
int Character::getAttack() const {
	const ItemStats* ws = m_equipment.m_weapon ? m_equipment.m_weapon->getItemStats() : nullptr;
	if (ws && ws->m_maxDamage > 0) {
		return ws->m_minDamage + std::rand() % (ws->m_maxDamage - ws->m_minDamage + 1);
	}
	return m_stats.m_attack; // «голый» монстр бьёт руками — базовой атакой
}
int Character::getDefense() const { return m_stats.m_defense; }

// Удары оружием — это физика
void Character::takeDamage(int amount) {
	takeDamage(amount, MagicElement::Physical);
}

// Получение урона от снарядов, магии и оружия — единая точка
void Character::takeDamage(int amount, MagicElement element) {
	if (!isAlive() || m_invincible) return;   // мёртвый и неуязвимый урона не получают

	m_stats.m_life = std::max(0, m_stats.m_life - applyDamage(amount, element));
	m_takingDamage = true;
	m_invincible = true;                      // включаем неуязвимость после удара

	if (m_stats.m_life <= 0) {
		m_stats.m_life = 0;
		m_dying = true;                       // getRating подхватит анимацию смерти
	}
}

int Character::applyDamage(int amount, MagicElement element) const {
	if (element == MagicElement::Physical) {
		// Физика против защиты: плоский вычет.
		// TODO: формула попадания/урона по канону, когда дойдём до боя оружием
		return std::max(0, amount - m_stats.m_defense);
	}

	int resist = 0;
	switch (element) {
	case MagicElement::Fire:      resist = m_stats.m_resistFire;    break;
	case MagicElement::Lightning: resist = m_stats.m_resistLighting; break;
	case MagicElement::Magic:     resist = m_stats.m_resistMagic;   break;
	default: break;
	}
	resist = std::min(kMaxResist, std::max(0, resist));
	return std::max(0, amount - amount * resist / 100);
}

bool Character::isAlive() const {
	// Умирающий (анимация смерти ещё идёт) и мёртвый урона не принимают
	return !m_dying && !m_isDead && m_stats.m_life > 0;
}


// Цель для попадания снаряда, магии
sf::FloatRect Character::getBounds() const {
	// TODO: если у Entity есть своя функция охвата (getGlobalBounds
	// спрайта или фигуры) — подставь её, чтобы прямоугольник совпадал
	// с тем, чем рисуешь
	return getWorldCoordSolid();
}


// Передача оружия монстру
void Character::equipFromRegistry(const std::string& itemName) {
	const auto* itemData = ItemRegistry::getInstance().getByName(itemName);
	if (!itemData) {
		std::cerr << "ERROR: Item '" << itemName << "' not found in CSV! Check spelling.\n";
		return;
	}
	auto item = std::make_unique<ItemEntity>(m_context, itemData);
	m_equipment.m_weapon = item.get();          // слот держит сырой указатель
	m_ownedEquipment.push_back(std::move(item)); // владение у персонажа
}



// --- Флаги состояния ---
bool Character::isAttacking() const { return m_attacking; }
bool Character::isMoving() const { return m_movement.isMoving(); }
bool Character::isDying() const { return m_dying; }
bool Character::isDead() const { return m_isDead; }
bool Character::isTakingDamage() const { return m_takingDamage; }
bool Character::isGuarding() const { return m_guarding; }
bool Character::isInvincible() const { return m_invincible; }

void Character::setAttacking(bool v) { m_attacking = v; }
void Character::setDying(bool v) { m_dying = v; }
void Character::setInvincible(bool v) { m_invincible = v; }
void Character::setGuarding(bool v) { m_guarding = v; }

// --- Движение ---
Direction Character::getDirection() const { return m_movement.getDirection(); }
void Character::setDirection(Direction dir) { m_movement.setDirection(dir); }

void Character::move(const sf::Vector2f& offset) {
	m_position += offset; // коллизии с картой добавим сюда позже
}

//Система столкновений
bool Character::tryMove(const sf::Vector2f& delta, CollisionChecker& checker, Entity** outNpc)
{
	if (outNpc) *outNpc = nullptr;

	const sf::FloatRect base = getWorldCoordSolid();
	sf::Vector2f moved = getPosition();
	const float startX = moved.x, startY = moved.y;

	// То же условие блокировки, но теперь запоминает преградившую сущность
	auto blocked = [&](const sf::Vector2f& d) -> bool
	{
		const sf::FloatRect probe(base.left + d.x, base.top + d.y,
			base.width, base.height);
		if (checker.isSolidZone(probe)) return true;   // стены карты
		if (Entity* obstacle = checker.checkZone(probe, this))
		{
			if (outNpc) *outNpc = obstacle;            // вот и наш кандидат на диалог
			return true;
		}
		return false;
	};

	if (delta.x != 0.f)
		if (!blocked({ delta.x, 0.f })) moved.x += delta.x;

	if (delta.y != 0.f)
		if (!blocked({ 0.f, delta.y })) moved.y += delta.y;

	setPosition(moved);
	return moved.x != startX || moved.y != startY;
}



void Character::setCommandDirection(Direction dir) {
	m_movement.setCommandDirection(dir);
}

// --- Обновление ---
void Character::update(sf::Time const dt) {
	if (!m_dying) {
		m_movement.update(*this, dt);
		updateInvincibilityTimer();
	}

	updateAnimation(dt); // вызывается всегда, включая смерть
}

// --- Утилиты сетки ---
int Character::getRow() const {
	// Осторожно: solid_area_world должен быть валидным (не 0x0)
	return static_cast<int>((m_position.y + m_solidAreaWorld.top) / 32);
}

int Character::getCol() const {
	return static_cast<int>((m_position.x + m_solidAreaWorld.left) / 32);
}

void Character::updateInvincibilityTimer() {
	if (m_invincible) {
		m_invincibleCounter++;
		if (m_invincibleCounter > 60) { // ~1 секунда при 60 FPS
			m_invincible = false;
			m_invincibleCounter = 0;
		}
	}
	else {
		m_takingDamage = false; // сбрасываем флаг получения урона, когда неуязвимость кончилась
	}
}

// Помощник: действие закончилось, только если его анимация действительно
// стояла текущей и доиграла до конца
bool Character::actionFinished(AS state) const {
	return m_currentState == state && animationEnded();
}

AnimationState Character::getRating() {
	// Смерть — необратима: любые другие флаги игнорируются
	if (m_dying) {
		return AnimationState::Dying;
	}

	if (m_takingDamage) {
		m_attacking = false;
		m_destroying = false;
		m_healing = false;
		m_guarding = false;
		if (!actionFinished(AnimationState::TakeDamage)) {
			return AnimationState::TakeDamage;
		}
		m_takingDamage = false; // анимация урона доиграла — действие закончилось
	}
	if (m_guarding) {
		m_attacking = false;
		m_destroying = false;
		m_healing = false;
		if (!actionFinished(AnimationState::Guarding)) {
			return AnimationState::Guarding;
		}
		m_guarding = false;
	}
	if (m_healing) {
		m_destroying = false;
		m_attacking = false;
		if (!actionFinished(AnimationState::Healing)) {
			return AnimationState::Healing;
		}
		m_healing = false;
	}
	if (m_attacking) {
		if (!actionFinished(AnimationState::Attacking)) {
			return AnimationState::Attacking;
		}
		m_attacking = false;
	}

	if (m_movement.isMoving()) {
		// Враг рядом — движение в атакующей позе; мирная зона — свободная ходьба
		return m_isEnemyNearby ? AnimationState::Movement : AnimationState::PeacefulWalk;
	}

	// Покой: рядом враг — боевая стойка, мирная зона — стоит, опустив руки
	return m_isEnemyNearby ? AnimationState::AttackingPose : AnimationState::Nothing;
}

// Раньше была AnimationRanking
void Character::updateAnimation(sf::Time const dt) {
	AS state = static_cast<AS>(getRating());

	// Смена состояния или направления — решение принимает база
	if (state != m_currentState || m_prevDir != getDirection()) {
		m_currentState = state;
		m_prevDir = getDirection();
		playState(state);        // а исполняет наследник
	}

	tickAnimation(dt);           // тик анимации — всегда
}



