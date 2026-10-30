#include "objects/hunter_bow.hpp"
#include "objects/sprite_effect.hpp"
#include "main/shared_context.hpp"

HunterBow::HunterBow(SharedContext& context) : Bow(context), m_context(context), m_animator(m_sprite)
{
	auto stats = getItemStats();
	m_name = L"Hunter bow";
	stats->m_description = L"Охотничий лук. Поражающая сила – 2-6, \nпрочность – 40,	\nтребования – 20 STR, 35 DEX";
	stats->m_price = 300;
	stats->m_attackSpeed = 5; // Скорость прокручивания анимации атаки, пока не реализовано
	stats->m_minDamage = 2;
	stats->m_maxDamage = 6;
	stats->m_durability = 40;
	stats->m_needStrength = 20;
	stats->m_needDexterity = 35;
	stats->m_knockBackPower = 100.f;

	// 1. Загружаем текстуру анимации
	m_texture = AssetManager::getTexture("res/items/bow.png");

	// 2. Вызываем getSprite с полными именами переменных.
	// Он не хранит ничего внутри себя — он просто пишет в наши локальные спрайты.
	getSprite(m_texture, 13, 1, m_firstFrame, m_secondFrame, m_lastFrame);

	// Текстура для отображения предмета в инвентаре
	m_primaryTexture = AssetManager::getTexture("res/objects/bow/Hunters Bow.png");
	// Заполняем m_primarySprite для отображения предмета в инвентаре
	m_primarySprite.setTexture(m_primaryTexture);

	m_outputSprite = m_lastFrame;

	// Параметры: sf::Sprite& outSprite, sf::Texture& outTexture, const sf::Sprite& source
	SpriteEffect::createStrokedSprite(m_strokeSprite, m_strokeTexture, m_lastFrame);

	// Параметры: sf::Sprite& outSprite, sf::Texture& outTexture, const sf::Texture& source
	SpriteEffect::createRedSprite(m_redSprite, m_redTexture, m_texture);

	// 5. Связываем указатели родителя с нашими объектами.
	setAnimationPointers(
		&m_firstFrame,
		&m_secondFrame,
		&m_lastFrame,
		&m_strokeSprite,
		&m_redSprite,
		&m_primarySprite
	);

	m_animator.loadItemAnimation("bow", "res/items/bow.png", 13, 12.0f, false);
}

void HunterBow::update(sf::Time const dt) {
	// Сначала обновляем анимацию — чтобы getCurrentFrame() был актуальным
	m_animator.update(dt);

	// Логика звука: играем ровно на 2-м кадре, только один раз за цикл анимации
	if (m_animator.getCurrentFrame() == 2 && !m_hasPlayedSound) {
		if (m_context.m_soundPlayerPtr) {
			// Вариант А: если у тебя уже есть enum для этого звука
			// m_context.m_soundPlayerPtr->play(SoundEffect::flipbow); 

			// Вариант Б: играем по пути (самый простой, пока нет enum)
			m_context.m_soundPlayerPtr->play("res/sound/items/flipbow.wav");
		}
		// Помечаем, что звук уже сработал в этой анимации
		m_hasPlayedSound = true;
	}
	// КРИТИЧЕСКИ ВАЖНО: сброс флага, когда анимация доходит до конца.
	// Иначе при следующем броске звук не проиграется.
	if (m_animator.getEndAnim()) {
		m_hasPlayedSound = false;
		// --- СТОП ПО ОКОНЧАНИЮ АНИМАЦИИ ---
		m_velocity = { 0.f, 0.f }; // гасим движение

		// Тут можно дополнительно сбросить аниматор в начало, если нужно:
		// m_animator.reset(); 
	}
}


void HunterBow::draw(sf::RenderTarget& target) const {
	sf::Sprite drawSprite = m_sprite;          // копия, чтобы не ломать оригинал
	drawSprite.setPosition(m_position);        // позиция из Entity
	target.draw(drawSprite);

	// --- ОТРИСОВКА ОБВОДКИ (outline) ---
	if (m_outline && m_strokeSpritePtr) {
		sf::Sprite outlineSprite = *m_strokeSpritePtr;
		outlineSprite.setPosition(m_position);
		target.draw(outlineSprite);
	}
}


HunterBow::~HunterBow() {}

