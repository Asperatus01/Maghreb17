#pragma once

#include <SFML/Graphics.hpp>
#include "entities/enemy.hpp"
#include "main/animator.hpp"

class Animator;
class Skelbow : public Enemy
{
public:
	Skelbow(SharedContext& context);
	virtual                ~Skelbow();
		
	void                   playState(AS state);
	
	void                   tickAnimation(sf::Time const dt);

	bool animationEnded() const override { return m_animator.getEndAnim(); }

	bool isUndead() const override { return true; }   // HolyBolt бьёт только нежить

	void                   draw(sf::RenderTarget& target) const;

private:
	///////////////////////////////////////////////////////////////////
	/// Расшифровка названий анимаций:
	/// att(sklbwa) - the skeleton attacks with a bow - скелет атакует луком
	/// death(sklbwd) - the skeleton is dying - скелет умирает
	/// harm(sklbwh) - the skeleton takes health damage - скелет получает урон здоровью
	/// sap(sklbwn) - the skeleton does nothing - скелет ничего не делает
	/// resur(sklbws) - skeleton saving - скелет возрождается
	/// walk(sklbww) - the skeleton walks - скелет гуляет
	/////////////////////////////////////////////////////////////////
	void                 loadAnimation();

	void takeDamage(int amount, MagicElement element);
		
	
	// Анимация
	sf::Sprite m_sprite;
	Animator m_animator;

	SharedContext& m_context;
};

