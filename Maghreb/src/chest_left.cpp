#include "objects/chest_left.hpp"
#include "main/shared_context.hpp"
#include "main/asset_setter.hpp"
#include <iostream>


bool ChestLeft::contains(const sf::Vector2f& pos) const {
	const auto hitbox = getWorldCoordSolid();
	// Защита от некорректного прямоугольника (если спрайт не задан или зона нулевая)
	if (hitbox.width <= 0.f || hitbox.height <= 0.f) {
		return false;
	}
	bool result = hitbox.contains(pos);
	return result;
}


void ChestLeft::onMouseClick(const sf::Vector2f& /*pos*/) {
	if (m_isOpened) {
		return; // Уже открыт — ничего не делаем
	}
	m_isOpened = true;          // помечаем, что начали открывать
	m_currentFrameIndex = 0;    // начинаем с первого кадра
	if (m_context.m_soundPlayerPtr) {
		m_context.m_soundPlayerPtr->play("res/sound/items/chest.wav");
	}
}


void ChestLeft::setPosition(const sf::Vector2f& pos) {
	for (auto& sprite : m_spriteVect) {
		sprite.setPosition(pos);
	}
	Entity::setPosition(pos);
}

void ChestLeft::setPosition(float x, float y) {
	sf::Vector2f pos(x, y);
	for (auto& sprite : m_spriteVect) {
		sprite.setPosition(pos);
	}
	Entity::setPosition(x, y);
}

void ChestLeft::update(sf::Time const dt) {
	// Первая часть это открытие самого ларца
	// Конвертируем в float (в секундах) — это стандарт для игровой логики
	const float frameDt = dt.asSeconds();

	if (!m_isOpened) {
		return;
	}

	m_openTimer += frameDt;

	if (m_openTimer >= m_frameDuration) {
		m_openTimer -= m_frameDuration;

		++m_currentFrameIndex;
		if (m_currentFrameIndex >= m_spriteVect.size()) {
			m_currentFrameIndex = m_spriteVect.size() - 1;
		}
		// Проверка конца анимации
		if (!m_lootGiven && !m_spriteVect.empty() &&
			m_currentFrameIndex == static_cast<int>(m_spriteVect.size()) - 1) {

			m_lootGiven = true;          // Флаг: лут выдан (логически)
			m_needsLootSpawn = true;    // <-- НОВЫЙ ФЛАГ: "пожалуйста, создай меня в мире"
		}
	}
}

void ChestLeft::draw(sf::RenderTarget& target) const {
	Entity::draw(target);
	sf::Sprite drawSprite = m_spriteVect[m_currentFrameIndex];
	drawSprite.setPosition(m_position);
	target.draw(drawSprite);
}


