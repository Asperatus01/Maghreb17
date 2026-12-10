#include "monsters/skelbow.hpp"
#include "entities/character.hpp"
//#include <Ai/PathFinder.h>
//#include <Entity/Player.h>
//#include <Objects/Arrow.h>
//#include <Objects/Bow.h>
#include <cmath>


Skelbow::Skelbow(SharedContext& context)
	: Enemy(context)
	, m_context(context)
	, m_animator(m_sprite)
{
	// SKELETON STATE
	//m_type = EntityType::type_monster; - задаётся в Enemy
	setName(L"Скелет-лучник");
	m_description = L"Скелет-лучник";
	// Размер кадра 128х96
	m_solidAreaWorld = { 54, 40, 30, 31 };
	m_stats.m_speed = 60;
	m_stats.m_detDistance = 12;
	m_stats.m_attackDistance = 10;
	m_stats.m_life = 20;
	m_stats.m_level = 1;
	//m_stats.m_attack = атака голыми руками, для лучника не нужна
	m_stats.m_defense = 0;

	equipFromRegistry("Short Bow"); // всё: слот заполнен, владение у монстра
	loadAnimation();
}

Skelbow::~Skelbow() {}

///////////////////////////////////////////////////////////////////
/// Расшифровка названий анимаций:
/// att(sklbwa) - the skeleton attacks with a bow - скелет атакует луком
/// death(sklbwd) - the skeleton is dying - скелет умирает
/// harm(sklbwh) - the skeleton takes health damage - скелет получает урон здоровью
/// sap(sklbwn) - the skeleton does nothing - скелет ничего не делает
/// resur(sklbws) - skeleton saving - скелет возрождается
/// walk(sklbww) - the skeleton walks - скелет гуляет
/////////////////////////////////////////////////////////////////
void Skelbow::loadAnimation() {
	// Изображения для всех анимаций
	m_animator.loadAnimation("att", "res/monsters/skelbow/sklbwa.png", 16, 8, 5.f, false);
	m_animator.loadAnimation("death", "res/monsters/skelbow/sklbwd.png", 16, 8, 16.f, false);
	m_animator.loadAnimation("harm", "res/monsters/skelbow/sklbwh.png", 5, 8, 5.f, false);
	m_animator.loadAnimation("sap", "res/monsters/skelbow/sklbwn.png", 9, 8, 6.f, true);
	m_animator.loadAnimation("resur", "res/monsters/skelbow/sklbws.png", 16, 8, 16.f, false);
	m_animator.loadAnimation("wap", "res/monsters/skelbow/sklbww.png", 8, 8, 8.f, true);

	m_animator.switchAnimation("sap");
}

void Skelbow::takeDamage(int amount, MagicElement element) {
	Character::takeDamage(amount, element);
	// здесь позже: анимация страдания, звук, ИИ-переход «меня ударили»,
	// а если isAlive() стал false — смерть, опыт, лут
}


void Skelbow::playState(AS state) {
	auto it = s_stateToAnim.find(state);
	if (it == s_stateToAnim.end()) return;

	m_animator.setDirection(getDirection());
	m_animator.loadDirectionalAnimation(it->second);
}

void Skelbow::tickAnimation(sf::Time const dt) {
	m_animator.setDirection(getDirection()); // поворот без смены состояния
	m_animator.update(dt);
}

void Skelbow::draw(sf::RenderTarget& target) const {
	Entity::draw(target);
	sf::Sprite drawSprite = m_sprite;          // копия, чтобы не ломать оригинал
	drawSprite.setPosition(m_position);        // позиция из Entity
	target.draw(drawSprite);

}



