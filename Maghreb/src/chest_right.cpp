#include "objects/chest_right.hpp"
#include <iostream>

bool ChestRight::contains(const sf::Vector2f& pos) const {
	const auto hitbox = getWorldCoordSolid();
	// Защита от некорректного прямоугольника (если спрайт не задан или зона нулевая)
	if (hitbox.width <= 0.f || hitbox.height <= 0.f) {
		return false;
	}
	std::cerr << "[HITBOX] SolidAreaDefault = {"
		<< m_solidAreaWorldDefault.left << ", "
		<< m_solidAreaWorldDefault.top << ", "
		<< m_solidAreaWorldDefault.width << "x"
		<< m_solidAreaWorldDefault.height << "}\n";

	std::cerr << "[HITBOX] m_solidAreaWorld (actual) = {"
		<< hitbox.left << ", "
		<< hitbox.top << ", "
		<< hitbox.width << "x"
		<< hitbox.height << "}\n";

	std::cerr << "[HITBOX] Mouse world pos = ("
		<< pos.x << ", " << pos.y << ")\n";

	bool result = hitbox.contains(pos);
	std::cerr << "[HITBOX] Contains? " << (result ? "YES" : "NO") << "\n\n";
	return result;
}

void ChestRight::onMouseClick(const sf::Vector2f& /*pos*/) {
	if (m_isOpened) {
		return; // Уже открыт — ничего не делаем
	}

	m_isOpened = true;          // помечаем, что начали открывать
	m_currentFrameIndex = 0;    // начинаем с нулевого кадра

	std::cerr << "[EVENT] ChestRight clicked: opening started.\n";
	// Тут можно добавить проигрывание звука (через твой SoundManager)
	if (m_context.m_soundPlayerPtr) {
		m_context.m_soundPlayerPtr->play("res/sound/items/chest.wav");
		std::cerr << "[ItemEntity] Sound played: " << "res/sound/items/chest.wav" << "\n";
	}
}

void ChestRight::setPosition(const sf::Vector2f& pos) {
	for (auto& sprite : m_spriteVect) {
		sprite.setPosition(pos);
	}
	Entity::setPosition(pos);
}

void ChestRight::setPosition(float x, float y) {
	sf::Vector2f pos(x, y);
	for (auto& sprite : m_spriteVect) {
		sprite.setPosition(pos);
	}
	Entity::setPosition(x, y);
}

void ChestRight::update(sf::Time const dt) {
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

		// Если дошли до последнего кадра — ларец открыт
		if (m_currentFrameIndex == m_spriteVect.size() - 1) {
			// Флаг уже стоит true, но можно добавить выдачу лута ровно один раз
			if (!m_lootGiven && m_currentFrameIndex == static_cast<int>(m_spriteVect.size()) - 1) {
				m_lootGiven = true;
				std::cerr << "[EVENT] ChestLeft fully opened, loot given.\n";
				// Тут логика выдачи предмета: m_context.m_aSetterPtr->m_obj.push_back(...)
			}
		}
	}
}

void ChestRight::draw(sf::RenderTarget& target) const {
	Entity::draw(target);
	sf::Sprite drawSprite = m_spriteVect[m_currentFrameIndex];
	drawSprite.setPosition(m_position);
	target.draw(drawSprite);
}

