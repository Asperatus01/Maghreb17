#include "entities/player.hpp"
#include "main/animation_holder.hpp" 
#include <iostream>

static constexpr float kTileSize = 32.f;

Player::Player(SharedContext& context)
	: Character(context), m_animator(m_sprite), m_context(context)
{
	m_type = EntityType::type_player;
	setName(L"Stephanie");

	// Базовые статы
	m_stats.m_speed = 70.f;
	m_stats.m_defaultSpeed = 70.f;
	m_stats.m_vitality = 10;
	m_stats.m_defaultVitality = 10;
	m_stats.m_maxLife = 10 + m_stats.m_vitality;
	m_stats.m_life = m_stats.m_maxLife;
	m_stats.m_maxMana = 30;
	m_stats.m_mana = m_stats.m_maxMana;
	m_stats.m_level = 1;
	m_stats.m_strength = 20;
	m_stats.m_defaultStrength = 20;
	m_stats.m_dexterity = 20;
	m_stats.m_defaultDexterity = 20;
	m_stats.m_magic = 20;
	m_stats.m_defaultMagic = 20;
	m_stats.m_pointsToDistribute = 5;
	m_stats.m_armorClass = 1;
	m_stats.m_accuracy = 100;
	m_stats.m_detDistance = 16;
	m_stats.m_talkDistance = 1;
	m_stats.m_experience = 0;
	m_stats.m_nextLevelExp = 100 * 2 * 2;

	// Заглушки для атаки/защиты
	m_stats.m_attack = 10;
	m_stats.m_defense = 5;

	m_solidAreaWorldDefault = { 38.f, 40.f, 20.f, 20.f };
	m_solidAreaWorld = m_solidAreaWorldDefault;

	//Начальная загрузка анимации
	m_animHolder.load("res/data/player_animations.json");
	m_animHolder.applyToAnimator(m_animator, "light", "bow");

	m_position = sf::Vector2f(40.f * kTileSize, 39.f * kTileSize);
	m_sprite.setPosition(m_position);

	// Настройка сообщения
	m_message.setStyle(sf::Text::Italic);
	m_message.setCharacterSize(16);
	m_message.setFillColor(sf::Color::White);
}

int Player::getAttack() const {
	return m_stats.m_attack;
}

int Player::getDefense() const {
	return m_stats.m_defense;
}

int Player::getAttackDistance() const {
	return 1;
}

// ================= ЗАГЛУШКИ БОЯ =================

void Player::attack() {}

void Player::destroyObject() {}

void Player::pickUpObject(int /*index*/) {}

void Player::dialogNpc(int /*index*/) {}

void Player::damagePlayer(Character* /*attacker*/) {}

void Player::damageMonster(Character* /*target*/) {}

void Player::damageInteractiveObject(Character* /*target*/) {}

bool Player::getCloseCombatWeapon() const {
	return false;
}

bool Player::findCloseCombatWeapons(EntityType /*type*/) const {
	return false;
}

// ================= ЗАГЛУШКИ РАССТОЯНИЙ =================

int Player::getTileDistance(int /*index*/) const {
	return 999;
}

int Player::getTileDistanceToMouse() const {
	return 0;
}

float Player::getDistanceToEntity(int /*index*/) const {
	return 999.f;
}

sf::Vector2f Player::getCenterEntity(int /*index*/) const {
	return { -1.f, -1.f };
}

void Player::checkLevelUp() {}

// ================= ЭКИПИРОВКА =================

void Player::equipItem(Entity* item) {
	// ЗАГЛУШКА: раскомментировать, когда InventoryComponent даст слоты
	//if (!item) return;
	//Entity*& targetSlot = getSlotForType(item->getType());
	//if (setEquipment(targetSlot, item)) {
	//	// триггер предзагрузки пакета анимации оружия + updateVisuals
	//}
}

// ================= СООБЩЕНИЯ =================

void Player::playState(AS state){
	std::string key = getAnimationKeyForState(state);
	if (key.empty()) return;

	m_animator.setDirection(getDirection());
	m_animator.loadDirectionalAnimation(key);
}        
void Player::tickAnimation(sf::Time const dt) {
	m_animator.setDirection(getDirection());
	m_animator.update(dt);
}   

void Player::changeAnimation() {
	m_animHolder.applyToAnimator(m_animator,
		AnimationHolder::armorKeyFor(m_equipment.m_armor),
		AnimationHolder::weaponKeyFor(m_equipment));
}

void Player::updateAttackKind() {
	// Пока экипировка не подключена — честно считаем руки ближним боем.
	// Когда появится лук в слоте: Ranged, любое ближнее оружие — CloseCombat
	m_attackKind = AttackKind::CloseCombat;
	// ЗАГЛУШКА: раскомментировать при подключении экипировки
	//m_attackKind = (m_equipment.m_weapon &&
	//	m_equipment.m_weapon->getType() == EntityType::type_bow)
	//	? AttackKind::Ranged : AttackKind::CloseCombat;
}

std::string Player::attackAnimKey() const {
	switch (m_attackKind) {
	case AttackKind::Fire:      return "fma";
	case AttackKind::Lightning: return "lma";
	case AttackKind::Frost:     return "qma";
	default:                    return "att"; // CloseCombat и Ranged — ключ решает пакет
	}
}

void Player::setupMessage(sf::Font /*font*/, sf::Text::Style /*style*/,
	unsigned int /*size*/, sf::Color /*color*/) {}

void Player::addMessage(const std::wstring& text) {
	sf::Text msg = m_message;
	msg.setString(text);
	m_messageVect.push_back(msg);
	m_messageTimer.push_back(0);
}

void Player::drawMessages(sf::RenderTarget& target, const sf::FloatRect& viewSpace) {
	float messageX = viewSpace.left + 32.f;
	float messageY = viewSpace.top + 32.f * 5;

	for (size_t i = 0; i < m_messageVect.size(); ) {
		sf::Text& msg = m_messageVect[i];

		// Тень
		msg.setFillColor(sf::Color::Blue);
		msg.setPosition(messageX + 2.f, messageY + 2.f);
		target.draw(msg);

		// Текст
		msg.setFillColor(sf::Color::Cyan);
		msg.setPosition(messageX, messageY);
		target.draw(msg);

		m_messageTimer[i]++;
		messageY += 25.f;

		if (m_messageTimer[i] > 180) {
			m_messageVect.erase(m_messageVect.begin() + i);
			m_messageTimer.erase(m_messageTimer.begin() + i);
		}
		else {
			++i;
		}
	}
}

void Player::updateMessages() {}

// ================= ЖИЗНЕННЫЙ ЦИКЛ =================

sf::Sprite& Player::getSprite() {
	return m_sprite;
}

InventoryComponent& Player::getInventory() {
	return m_inventory;
}

void Player::update(sf::Time const dt) {
	if (m_context.m_inDialogue) return; // Замораживаем игрока до окончания диалога
	handleInput(dt);          // ① клавиатура → командный канал
	Character::update(dt);    // ② движение, приоритеты, анимация — тем же кадром
	//m_sprite.setPosition(m_position); // синхронизация картинки с позицией
	updateMessages();
}

void Player::draw(sf::RenderTarget& target) const {
	Entity::draw(target);
	sf::Sprite drawSprite = m_sprite;          // копия, чтобы не ломать оригинал
	drawSprite.setPosition(m_position);        // позиция из Entity
	target.draw(drawSprite);
	
	//drawDebug(target); // включи при отладке коллизий
	//drawMessages(target, target.getView().getViewport()); // вернуть, когда пойдут сообщения
}

// ================= УПРАВЛЕНИЕ =================

void Player::handleInput(sf::Time /*dt*/) {
	// Клавиатура — второй клиент командного канала (наряду с ИИ монстров).
	// Тот же контракт, что у ИИ: каждый кадр — команда или Nothing.
	// Писатель в канал здесь один — сам ввод, никакого дублирующего движения.
	const bool up = sf::Keyboard::isKeyPressed(sf::Keyboard::W);
	const bool down = sf::Keyboard::isKeyPressed(sf::Keyboard::S);
	const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::A);
	const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::D);

	Direction dir = Direction::Nothing;
	if (up && left)   dir = Direction::UpLeft;
	else if (up && right)  dir = Direction::UpRight;
	else if (down && left) dir = Direction::DownLeft;
	else if (down && right)dir = Direction::DownRight;
	else if (up)           dir = Direction::Up;
	else if (down)         dir = Direction::Down;
	else if (left)         dir = Direction::Left;
	else if (right)        dir = Direction::Right;

	setCommandDirection(dir);

	// Дебаг-клавиши (временные)
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::K)) m_stats.m_life -= 2;
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::L)) m_stats.m_mana -= 2;
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space)) m_guarding = true;
}

// ================= ЗАГЛУШКИ СТАРОЙ СХЕМЫ =================

void Player::handleGuardAndCounters() {
	//updateInvincibilityTimer();
}

void Player::handleArrowShooting() {
	if (!m_shootArrow) return;
	m_shootArrow = false;
}

void Player::animationRanking(sf::Time /*dt*/) {}

void Player::animationControl() {}

// ================= ОТЛАДКА =================

void Player::drawDebug(sf::RenderTarget& target) {
	m_rectCollision.setPosition(
		m_position.x + m_solidAreaWorld.left,
		m_position.y + m_solidAreaWorld.top
	);
	m_rectCollision.setSize(
		sf::Vector2f(m_solidAreaWorld.width, m_solidAreaWorld.height)
	);
	m_rectCollision.setFillColor(sf::Color(0, 255, 0, 128));
	target.draw(m_rectCollision);
}
