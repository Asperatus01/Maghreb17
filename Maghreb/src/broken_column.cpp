#include "objects/broken_column.hpp" 
#include <iostream>

void BrokenColumn::setPosition(const sf::Vector2f& pos) {
	m_staticSprite.setPosition(pos);
	Entity::setPosition(pos);
}

void BrokenColumn::setPosition(float x, float y) {
	m_staticSprite.setPosition(x, y);
	Entity::setPosition(x, y);
}

void BrokenColumn::draw(sf::RenderTarget& target) const {
	Entity::draw(target);
	sf::Sprite drawSprite = m_staticSprite;  // копия, чтобы не ломать оригинал
	drawSprite.setPosition(m_position);      // позиция из Entity
	target.draw(drawSprite);
}
