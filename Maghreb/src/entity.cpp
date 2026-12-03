#include "entities/entity.hpp"
#include "objects/item_entity.hpp"
#include "main/asset_setter.hpp"
#include <random>
#include <iostream>

// Конструктор: принимает ссылку, инициализирует ссылку
Entity::Entity(SharedContext& context)
	: m_context(context)
	, m_position(0.f, 0.f)
	, m_solidAreaWorld(0.f, 0.f, 32.f, 32.f)
	, m_solidAreaInv(0.f, 0.f, 0.f, 0.f)
	, m_type(EntityType::type_unknown)
	, m_collision(true)
	, m_name(L"")                 // <-- Важно: инициализируем пустым
	, m_flipSoundPath("")
	, m_invSoundPath("")
    , m_invTexturePath("")
	, m_description(L"")
	, m_itemStats(ItemStats{}) // <-- Создаём валидный объект сразу. 
							   // Теперь getItemStats() НИКОГДА не вернёт nullptr.           
{}

Entity::~Entity() = default;

sf::FloatRect Entity::getWorldCoordSolid() const {
	return {
		m_position.x + m_solidAreaWorld.left,
		m_position.y + m_solidAreaWorld.top,
		m_solidAreaWorld.width,
		m_solidAreaWorld.height
	};
}

sf::Vector2f Entity::getCenter() const {
	return {
		m_position.x + m_solidAreaWorld.left + m_solidAreaWorld.width / 2.f,
		m_position.y + m_solidAreaWorld.top + m_solidAreaWorld.height / 2.f
	};
}

void Entity::getAnimationData(
	const std::string& texturePath,
	unsigned int frameCol,
	unsigned int frameRow,
	std::vector<sf::Sprite>& outSpriteVect
) {
	const sf::Texture& tex = AssetManager::getTexture(texturePath); // твой проверенный вызов

	sf::Vector2u size = tex.getSize();
	int frameWidth = static_cast<int>(size.x) / static_cast<int>(frameCol);
	int frameHeight = static_cast<int>(size.y) / static_cast<int>(frameRow);

	outSpriteVect.clear();
	outSpriteVect.reserve(frameCol * frameRow);

	sf::Sprite frameSprite;
	frameSprite.setTexture(tex, true); // true — не копировать текстуру

	for (unsigned int i = 0; i < frameRow; ++i) {
		for (unsigned int j = 0; j < frameCol; ++j) {
			int x = static_cast<int>(j) * frameWidth;
			int y = static_cast<int>(i) * frameHeight;

			frameSprite.setTextureRect(sf::IntRect(x, y, frameWidth, frameHeight));
			outSpriteVect.push_back(frameSprite);
		}
	}
}

void Entity::move(float dx, float dy) {
	 m_position.x += dx;
	 m_position.y += dy;
}
void Entity::setLoot(std::unique_ptr<ItemEntity> loot) { m_loot = std::move(loot); }

std::unique_ptr<ItemEntity> Entity::releaseLoot(Entity& storage) {
	// Создаётся один раз при первом вызове, живёт до конца программы
	static std::mt19937 rng(std::random_device{}());
	static std::uniform_real_distribution<float> distX(-50.f, -20.f); // всегда влево
	static std::uniform_real_distribution<float> distY(20.f, 50.f);
	if (!m_loot)
		return nullptr;

	const sf::FloatRect storageZone = storage.getWorldCoordSolid();
	const sf::FloatRect lootZone = m_loot->getWorldCoordSolid();

	// X: центры зон совпадают; Y: низ лута — на низ ларца
	const float dx = (storageZone.left + storageZone.width / 2.f)
		- (lootZone.left + lootZone.width / 2.f);
	const float dy = (storageZone.top + storageZone.height)
		- (lootZone.top + lootZone.height);

	m_loot->move(dx, dy);
	m_loot->setVelocity({ distX(rng), distY(rng)});   // прыжок вбок — уже тут, а не при создании
	return std::move(m_loot);
}


void Entity::update(sf::Time const dt) {
	// Заглушка
}

void Entity::draw(sf::RenderTarget& target) const {
	// --- ОТЛАДКА: ХИТБОКС ---
#ifdef DEBUG_DRAW_HITBOX
	if (m_context.m_debugMode) {
		const sf::Vector2f pos = m_position;

		sf::RectangleShape rect(sf::Vector2f(
			static_cast<float>(m_solidAreaWorld.width),
			static_cast<float>(m_solidAreaWorld.height)
		));

		rect.setPosition(pos.x + static_cast<float>(m_solidAreaWorld.left),
			pos.y + static_cast<float>(m_solidAreaWorld.top));

		rect.setFillColor(sf::Color::Transparent);
		rect.setOutlineThickness(2.f);
		rect.setOutlineColor(sf::Color::Yellow);

		target.draw(rect);
	}
#endif
}
