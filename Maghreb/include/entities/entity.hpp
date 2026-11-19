#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include "main/shared_context.hpp"
#include "objects/item_stats.hpp"
#include "main/asset_manager.hpp"
#include "sound/sound_player.hpp"
#include "utils/type_converter.hpp"

class Entity {
public:
	explicit Entity(SharedContext& context);
	virtual ~Entity() = default;

	// --- Имя / Уникальный ID (новое) ---
	const std::wstring& getName() const { return m_name; }
	void setName(const std::wstring& name) { m_name = name; }
	void setName(const std::string& nameUtf8) {
		// Если CSV в UTF-8, а нужно wstring — можно добавить простую конвертацию, 
		// но пока оставим только wstring-версию для простоты.
		m_name = std::wstring(nameUtf8.begin(), nameUtf8.end());
	}
	   
	sf::Vector2f getPosition() const { return m_position; }

	// ВАЖНО: virtual здесь обязателен!
	virtual void setPosition(const sf::Vector2f& pos) { m_position = pos; };

	// Если у тебя есть перегрузка с float x, y — тоже сделай её virtual
	virtual void setPosition(float x, float y) { m_position = { x, y }; };

	// Начальная установка позиции в тайлах
	virtual void setPositionTile(const sf::Vector2i& pos) {
		sf::Vector2f output{ pos.x * 32.0f, pos.y * 32.0f };
		m_position = output;
	};

	// Начальная установка позиции в тайлах
	virtual void setPositionTile(int x, int y) { m_position = { x * 32.0f, y * 32.0f }; };

	void setVelocity(sf::Vector2f v) { m_velocity = v; }


	sf::FloatRect getSolidArea() const { return m_solidAreaWorld;}
	void setSolidArea(const sf::FloatRect& area) {	m_solidAreaWorld = area;}

	sf::FloatRect getWorldCoordSolid() const;
	sf::Vector2f getCenter() const;

	EntityType getType() const { return m_type;	}
	void setType(EntityType type) {	m_type = type; }

	/*EntityType getType() const { return m_type; }
	const wchar_t* getName() const { return m_name.c_str(); }*/

	bool getCollision() const {	return m_collision;	}
	void setCollision(bool collision) {	m_collision = collision; }

	SharedContext& getContext() const {	return m_context; }

	// ВАЖНО: теперь возвращаем указатель, а не ссылку, так как статы может и не быть
	ItemStats* getItemStats() {
		return m_itemStats.has_value() ? &m_itemStats.value() : nullptr;
	}

	const ItemStats* getItemStats() const {
		return m_itemStats.has_value() ? &m_itemStats.value() : nullptr;
	}

	void setInInventory(bool value) { m_inInventory = value; }
	bool isInInventory() const { return m_inInventory; }

	void setDressed(bool value) { m_dressed = value; }
	bool isDressed() const { return m_dressed; }

	void setTwoHandedWeapon(bool value) { m_twoHandedWeapon = value; }
	bool isTwoHandedWeapon() const { return m_twoHandedWeapon; }

	void setShowItem(bool value) { m_showItem = value; }
	bool isShowItem() const { return m_showItem; }

	void setOpened(bool value) { m_opened = value; }
	bool isOpened() const { return m_opened; }

	void setOutline(bool state) { m_outline = state; }

	// Проигрывание анимации из AnimationHolder
	void setAnimated(bool animated) { m_isAnimated = animated; }
	bool isAnimated() const { return m_isAnimated; }
		

	// НОВЫЙ МЕТОД: помощник для проигрывания звука
	void playSound(const std::string& path) {
		if (m_context.m_soundPlayerPtr) {
			m_context.m_soundPlayerPtr->play(path);
		}
	}

	// Проверка попадания: точка в хитбоксе?
	// const — потому что проверка не должна менять состояние
	virtual bool contains(const sf::Vector2f& pos) const { return false; };

	// Реакция на клик: тут можно менять состояние (флаг clicked, прочность и т.п.)
	virtual void onMouseClick(const sf::Vector2f& pos) {};

	void getAnimationData(
		const std::string& texturePath,
		unsigned int frameCol,
		unsigned int frameRow,
		std::vector<sf::Sprite>& outSpriteVect);

	// Блок функций для управления лутом
	void setLoot(std::unique_ptr<Entity> loot) { m_loot = std::move(loot); }
	std::unique_ptr<Entity> releaseLoot() {	return std::move(m_loot); }
	bool hasLoot() const {	return m_loot != nullptr;}

	virtual void update(sf::Time const dt);
	virtual void draw(sf::RenderTarget& target) const;
	virtual void use();

	// --- Виртуальные запросы о типе ---
	virtual bool isNpc() const { return false; }
	virtual bool isEnemy() const { return false; }
	virtual bool isPlayer() const { return false; }
	
	bool m_needsLootSpawn = false;          // Создайте меня в мире 
	bool m_hasPlayedSound = false;          // Уже проигрывался звук?
	sf::Vector2f m_velocity;                // Скорость смещения при выпадении предмета

protected:
	SharedContext& m_context;      // указатель вместо ссылки
	sf::Vector2f m_position;
	std::wstring m_description;
	sf::FloatRect m_solidAreaWorld;
	sf::FloatRect m_solidAreaInv;
	sf::FloatRect m_solidAreaWorldDefault;
	EntityType m_type = EntityType::type_unknown;
	std::string m_soundPath;
	std::string m_invTexturePath;
	
    sf::FloatRect m_boundingBox; // Рамка ограничивающая спрайт
    bool m_outline = false;      // Мышь навели на предмет
	
	bool m_isAnimated = false;              // Флаг: используем ли мы анимацию из Holder'а?
	
	bool m_inInventory = false;             // Предмет находится в инвентаре
	bool m_dressed = false;                 // Предмет экипировки надет 
	bool m_showItem = false;                // Показываем объект, например выпрыгивание из сундука
	bool m_twoHandedWeapon = false;         // Двуручное оружие
	bool m_opened = false;                  // Открытие сундука
	bool m_collision = true;                // Произошло столкновение

	// Дополнительные флаги, относящиеся к предметам
	bool m_canPlay = false;
	bool m_destroyed = false;         // уничтоженный объект
	bool m_imageItemUploaded;            // Флаг, обозначающий, что вместо указателя мыши загружено изображение предмета
	bool m_showParticles = false;       // Включаем анимацию брызг крови при рубке деревьев
	
	// Имя = уникальный идентификатор (из CSV)
	std::wstring m_name;
private:
	std::unique_ptr<Entity> m_loot;
	std::optional<ItemStats>  m_itemStats;  // Экземпляр класса данных инвентаря
};
