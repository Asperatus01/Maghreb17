#pragma once

#include "entity.hpp"
#include "stats_component.hpp"
#include "objects/equipment.hpp"
#include "main/animator.hpp"
#include "ai/movement_controller.hpp"
#include "ai/direction.hpp"
#include "main/animation_state.hpp"
#include "magic/missile.hpp"

class ItemEntity;


// ===== Классы атаки (общий рейтинг Attacking, различается только анимация) =====
enum class AttackKind {
	CloseCombat, // атака оружием вплотную — ключ решает пакет
	Ranged,      // дистанционная атака (лук у игрока, дальняя у монстров)
	Fire,        // магия огня    — "fma"
	Lightning,   // магия молний  — "lma"
	Frost        // магия холода  — "qma"
};

class Character : public Entity, public ICombatTarget {
public:
	typedef AnimationState AS;

	explicit Character(SharedContext& context);
	virtual ~Character() override;

	// Компоненты (доступ для наследников и системы)
	StatsComponent& getStats();
	Equipment& getEquipment();
	MovementController& getMovement();

	// Боевой интерфейс (общий для Player и Enemy)
	virtual int getAttack() const;
	virtual int getDefense() const;

	// --- ICombatTarget ---
	sf::FloatRect getBounds() const override;
	void takeDamage(int amount, MagicElement element) override;
	bool isAlive() const override;
	// isUndead() не переопределяем: дефолт false, его переопределит Monster

	// Боевой интерфейс: физический урон — частный случай элемента Physical
	void takeDamage(int amount);
	// --------------------

	// Состояние персонажа
	bool isAttacking() const;
	bool isMoving() const;
	bool isDying() const;
	bool isDead() const;
	bool isTakingDamage() const;
	bool isGuarding() const;
	bool isInvincible() const;

	void setAttacking(bool v);
	void setDying(bool v);
	void setInvincible(bool v);
	void setGuarding(bool v);

	// Движение
	Direction getDirection() const;
	void setDirection(Direction dir);
	sf::Vector2f getOffset() const;

	// Жизненный цикл
	void update(sf::Time const dt) override;
	
	// Утилиты (сетка/тайлы)
	int getRow() const;
	int getCol() const;

	// Писатель вида атаки — тот, кто им управляет:
	// у игрока производная экипировки, у монстра — контроллер ИИ
	void setAttackKind(AttackKind kind) { m_attackKind = kind; }
	
	// Передача оружия монстру
	void equipFromRegistry(const std::string& itemName);

	bool actionFinished(AS state) const;

	AnimationState getRating();

	void updateAnimation(sf::Time const dt);

	void move(const sf::Vector2f& offset);
	void setPosition(const sf::Vector2f& pos) { m_position = pos; }
	const sf::Vector2f& getPosition() const { return m_position; }

	// Пытаемся двигаться, это из системы столкновений
	bool tryMove(const sf::Vector2f& delta, CollisionChecker& checker,	Entity** outNpc = nullptr);

	void setCommandDirection(Direction dir);

	// --- Взаимодействие ---
	// Что происходит при взаимодействии игрока (диалог, торговля, атака...)
	virtual void interact() {}
	
	// --- Реплики: у базового персонажа их нет ---
	virtual const std::wstring& getDialogueId() const
	{
		static const std::wstring empty;
		return empty;
	}

protected:
	// Новые функции, пока не понятно рабочие или нет
	virtual void playState(AS state) = 0; // наследник знает свой аниматор
	virtual void tickAnimation(sf::Time const dt) = 0; // и свой Update
	virtual bool animationEnded() const = 0;   // доиграла ли текущая анимация

	// Урон после модификаторов (броня/сопротивление) — для сообщений и анимаций
	int applyDamage(int amount, MagicElement element) const;
	
	// Атрибуты атаки ////////////////////////////////////////////////
	AttackKind m_attackKind = AttackKind::CloseCombat;

	// Ключ анимации атаки: базовый — обычная атака, наследник уточняет
	virtual std::string attackAnimKey() const { return "att"; }

	std::string getAnimationKeyForState(AnimationState state) const;
	////////////////////////////////////////////////////////////////////

	// Карта связывает действия и соответствующие анимации
	static const std::unordered_map<AS, std::string> s_stateToAnim;
	
	StatsComponent m_stats;
	Equipment m_equipment;
	MovementController m_movement;

	// Флаги состояний
	//bool m_alive = true;
	bool m_dying = false;
	bool m_healing = false;
	bool m_resurrecting = false;
	bool m_destroying = false;           // Флаг устанавливается если игрок рубит дерево
	bool m_isDead = false;
	bool m_shootArrow = false;
    bool m_shootMagic = false;
	bool m_attacking = false;
	//bool m_isMoving = false; <-- объявлен в MovementController
	bool m_takingDamage = false;
	bool m_guarding = false;
	bool m_invincible = false;
	bool m_isEnemyNearby = true;
	int m_invincibleCounter = 0;

	// Предметы, которыми монстр (или игрок) владеет вне мира:
    // экипировка, лут в кармане и т.д.
	std::vector<std::unique_ptr<ItemEntity>> m_ownedEquipment;

	// Зона атаки (может использоваться и игроком, и врагом)
	sf::FloatRect m_attackZone;

	// Индекс цели (например, ID сущности, которую атакуем)
	int m_indexEntity = -1;

private:
	// Данные для анимации персонажей
	Direction m_prevDir = Direction::Nothing;
	AS m_currentState = AS::Nothing; // состояние, показанное монстру последним
	
	AnimationState getAnimationRating() const;
	
	void updateInvincibilityTimer();

	SharedContext m_context;
};
