#include "entities/character.hpp"
#include "objects/item_registry.hpp"
#include "objects/item_entity.hpp"
#include "main/collision_checker.hpp"
#include <iostream>
#include <memory>

//  арта одна на все персонажи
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

// ≈дина€ точка выбора ключа дл€ playState наследников:
// им€ из s_stateToAnim, атака подмен€етс€ видом атаки
std::string Character::getAnimationKeyForState(AnimationState state) const {
	auto it = s_stateToAnim.find(state);
	if (it == s_stateToAnim.end()) {
		return {}; // состо€ние не найдено Ч ничего не проигрываем
	}

	// ƒл€ атаки вместо базового ключа берЄм актуальный вид атаки
	if (state == AnimationState::Attacking) {
		return attackAnimKey();
	}

	return it->second;
}


Character::Character(SharedContext& context)
	: Entity(context), m_context(context)
{
	std::cerr << "[Stub] Character created\n";
	m_type = EntityType::type_monster; // по умолчанию монстр; Player переопределит в своЄм конструкторе
}

Character::~Character() = default; // вот здесь компил€тор видит ItemEntity целиком

StatsComponent& Character::getStats() { return m_stats; }
Equipment& Character::getEquipment() { return m_equipment; }
MovementController& Character::getMovement() { return m_movement; }

// –асчЄт атаки с оружием (без баффов)
int Character::getAttack() const {
	const ItemStats* ws = m_equipment.m_weapon ? m_equipment.m_weapon->getItemStats() : nullptr;
	if (ws && ws->m_maxDamage > 0) {
		return ws->m_minDamage + std::rand() % (ws->m_maxDamage - ws->m_minDamage + 1);
	}
	return m_stats.m_attack; // Ђголыйї монстр бьЄт руками Ч базовой атакой
}
int Character::getDefense() const { return m_stats.m_defense; }

void Character::takeDamage(int amount) {
	if (m_invincible) return;

	int damage = amount - m_stats.m_defense;
	if (damage < 0) damage = 0;

	m_stats.m_life -= damage;
	m_takingDamage = true;
	m_invincible = true; // включаем неу€звимость после удара

	if (m_stats.m_life <= 0) {
		m_stats.m_life = 0;
		m_dying = true;
	}
}

// ѕередача оружи€ монстру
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



// --- ‘лаги состо€ни€ ---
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

// --- ƒвижение ---
Direction Character::getDirection() const { return m_movement.getDirection(); }
void Character::setDirection(Direction dir) { m_movement.setDirection(dir); }

void Character::move(const sf::Vector2f& offset) {
	m_position += offset; // коллизии с картой добавим сюда позже
}

//—истема столкновений
bool Character::tryMove(const sf::Vector2f& delta, CollisionChecker& checker, Entity** outNpc)
{
	if (outNpc) *outNpc = nullptr;

	const sf::FloatRect base = getWorldCoordSolid();
	sf::Vector2f moved = getPosition();
	const float startX = moved.x, startY = moved.y;

	// “о же условие блокировки, но теперь запоминает преградившую сущность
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

// --- ќбновление ---
void Character::update(sf::Time const dt) {
	if (!m_dying) {
		m_movement.update(*this, dt);
		updateInvincibilityTimer();
	}

	updateAnimation(dt); // вызываетс€ всегда, включа€ смерть
}

// --- ”тилиты сетки ---
int Character::getRow() const {
	// ќсторожно: solid_area_world должен быть валидным (не 0x0)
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
		m_takingDamage = false; // сбрасываем флаг получени€ урона, когда неу€звимость кончилась
	}
}

// ѕомощник: действие закончилось, только если его анимаци€ действительно
// сто€ла текущей и доиграла до конца
bool Character::actionFinished(AS state) const {
	return m_currentState == state && animationEnded();
}

AnimationState Character::getRating() {
	// —мерть Ч необратима: любые другие флаги игнорируютс€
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
		m_takingDamage = false; // анимаци€ урона доиграла Ч действие закончилось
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
		// ¬раг р€дом Ч движение в атакующей позе; мирна€ зона Ч свободна€ ходьба
		return m_isEnemyNearby ? AnimationState::Movement : AnimationState::PeacefulWalk;
	}

	// ѕокой: р€дом враг Ч боева€ стойка, мирна€ зона Ч стоит, опустив руки
	return m_isEnemyNearby ? AnimationState::AttackingPose : AnimationState::Nothing;
}

// –аньше была AnimationRanking
void Character::updateAnimation(sf::Time const dt) {
	AS state = static_cast<AS>(getRating());

	// —мена состо€ни€ или направлени€ Ч решение принимает база
	if (state != m_currentState || m_prevDir != getDirection()) {
		m_currentState = state;
		m_prevDir = getDirection();
		playState(state);        // а исполн€ет наследник
	}

	tickAnimation(dt);           // тик анимации Ч всегда
}



