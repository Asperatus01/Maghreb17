#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include "main/shared_context.hpp"
#include "objects/item_stats.hpp"
#include "main/asset_manager.hpp"
#include "sound/sound_player.hpp"
#include "utils/type_converter.hpp"

class ItemEntity;

class Entity {
public:
	explicit Entity(SharedContext& context);
	virtual ~Entity();

	// --- Имя / Уникальный ID (новое) ---
	const std::wstring& getName() const { return m_name; }
	void setName(const std::wstring& name) { m_name = name; }
	void setName(const std::string& nameUtf8) {
		// Если CSV в UTF-8, а нужно wstring — можно добавить простую конвертацию, 
		// но пока оставим только wstring-версию для простоты.
		m_name = std::wstring(nameUtf8.begin(), nameUtf8.end());
	}

	const std::string getID() const { return m_id; }
	   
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

	const std::wstring getDescription() const { return m_description; } 

	sf::FloatRect getSolidArea() const { return m_solidAreaWorld;}
	void setSolidArea(const sf::FloatRect& area) {	m_solidAreaWorld = area;}

	sf::FloatRect getWorldCoordSolid() const;
	sf::Vector2f getCenter() const;

	EntityType getType() const { return m_type;	}
	void setType(EntityType type) {	m_type = type; }

	bool getCollision() const {	return m_collision;	}
	void setCollision(bool collision) {	m_collision = collision; }

	SharedContext& getContext() const {	return m_context; }

	// ВАЖНО: теперь возвращаем указатель, а не ссылку
	ItemStats* getItemStats() { return &m_itemStats; }
	const ItemStats* getItemStats() const { return &m_itemStats; }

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

	void move(float dx, float dy);

	// Проигрывание анимации из AnimationHolder
	void setAnimated(bool animated) { m_isAnimated = animated; }
	bool isAnimated() const { return m_isAnimated; }
		

	// НОВЫЙ МЕТОД: помощник для проигрывания звука
	void playSound(const std::string& path) {
		if (m_context.m_soundPlayerPtr) {
			m_context.m_soundPlayerPtr->play(path);
		}
	}

	void setFlipSoundPath(const std::string& path) { m_flipSoundPath = path; }
	void setInvSoundPath(const std::string& path) { m_invSoundPath = path; }
	const std::string& getFlipSoundPath() const { return m_flipSoundPath; }
	const std::string& getInvSoundPath() const { return m_invSoundPath; }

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

	virtual void update(sf::Time const dt);
	virtual void draw(sf::RenderTarget& target) const;
	
	void setLoot(std::unique_ptr<ItemEntity> loot); 
	std::unique_ptr<ItemEntity>  releaseLoot(Entity& storage);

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
	EntityType m_type = EntityType::type_unknown;
	std::string m_flipSoundPath;
	std::string m_invSoundPath;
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
	std::string m_id;
	std::wstring m_name;
	std::unique_ptr<ItemEntity> m_loot;
private:
	ItemStats  m_itemStats;  // Экземпляр класса данных инвентаря
};
