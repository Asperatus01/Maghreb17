#pragma once

#include "entities/character.hpp"
#include "main/animation_holder.hpp"
#include "registry/spell_registry.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

class Player : public Character {
public:
	explicit Player(SharedContext& context);
	~Player() override = default;

	// ===== Боевая система =====
	int getAttack() const override;
	int getDefense() const override;

	void attack();                                    // ЗАГЛУШКА
	void destroyObject();                             // ЗАГЛУШКА
	void pickUpObject(int index);                     // ЗАГЛУШКА
	void dialogNpc(int index);                        // ЗАГЛУШКА

	void damagePlayer(Character* attacker);           // ЗАГЛУШКА
	void damageMonster(Character* target);             // ЗАГЛУШКА
	void damageInteractiveObject(Character* target);  // ЗАГЛУШКА

	bool getCloseCombatWeapon() const;                // ЗАГЛУШКА
	bool findCloseCombatWeapons(EntityType type) const; // ЗАГЛУШКА
	int getAttackDistance() const;

	// ===== Расстояния =====
	int getTileDistance(int index) const;             // ЗАГЛУШКА
	int getTileDistanceToMouse() const;               // ЗАГЛУШКА
	float getDistanceToEntity(int index) const;       // ЗАГЛУШКА
	sf::Vector2f getCenterEntity(int index) const;    // ЗАГЛУШКА

	// ===== Прокачка =====
	void checkLevelUp();                              // ЗАГЛУШКА

	// ===== Сообщения =====
	void setupMessage(sf::Font font, sf::Text::Style style,
		unsigned int size, sf::Color color);          // ЗАГЛУШКА
	void addMessage(const std::wstring& text);
	void drawMessages(sf::RenderTarget& target, const sf::FloatRect& viewSpace);

	// ===== Заклинания =====
	SpellId getCurrentSpell() const { return m_currentSpell; }
	void setCurrentSpell(SpellId id) { m_currentSpell = id; }
	int getSpellLevel(SpellId id) const { return 1; }   // TODO: уровень из книги

	void spendMana(int amount) {
		if (amount <= 0) return;
		m_stats.m_mana = std::max(0, m_stats.m_mana - amount);
	}


	// ===== Геттеры =====
	sf::Sprite& getSprite();
	
	// ===== Жизненный цикл =====
	void update(sf::Time dt) override;
	void draw(sf::RenderTarget& target) const override;

	// ===== Экипировка =====
	void equipItem(Entity* item);                     // ЗАГЛУШКА

	// Вид атаки как производная экипировки
	void updateAttackKind();
	
	// Диалог, заклинания
	bool isPlayer() const override { return true; }

	
private:
	// Анимация: контракт базы (как у Skelbow). Пока пусто —
	// реализуем, когда появится пакет анимаций игрока
	void playState(AS state) override;
	void tickAnimation(sf::Time dt) override;
	bool animationEnded() const override { return m_animator.getEndAnim(); }
    
	void changeAnimation(); // пересобрать пакет по текущей экипировке

	std::string attackAnimKey() const override;


	SpellId m_currentSpell = SpellId::None;   // не выбрано ничего при старте



	// Компоненты
	sf::Sprite m_sprite;
	Animator m_animator;
	AnimationHolder m_animHolder;
	

	// Сообщения
	sf::Font m_font;
	sf::Text m_message;
	std::vector<sf::Text> m_messageVect;
	std::vector<int> m_messageTimer;
	void updateMessages();                            // ЗАГЛУШКА

	// Флаги из старой схемы — оживут вместе с боёвкой
	bool m_conventionalWeapons = true;
	bool m_amendment = false;
	bool m_shootArrow = false;
	int m_counter = 0;

	// Управление
	void handleInput(sf::Time dt);

	// Заглушки старой схемы (пока не вызываются — вернём по мере надобности)
	void handleGuardAndCounters();      // ЗАГЛУШКА
	void handleArrowShooting();         // ЗАГЛУШКА
	void animationRanking(sf::Time dt); // ЗАГЛУШКА старой схемы анимации
	void animationControl();            // ЗАГЛУШКА старой схемы анимации

	// Отладка
	void drawDebug(sf::RenderTarget& target);
	sf::RectangleShape m_rectCollision;

	SharedContext m_context;
};
