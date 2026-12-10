#pragma once

#include "shared_context.hpp"
#include "utils/type_converter.hpp"
#include <vector>
#include <memory> // <-- Обязательно для unique_ptr

class Entity;
class ItemEntity;
class Character;
class Projectile;
class Enemy;
struct ICombatTarget;

static constexpr float kTileSize = 32.f;

class AssetSetter {
public:
	explicit AssetSetter(SharedContext& context);
	~AssetSetter() = default; // Деструктор теперь можно оставить пустым!

	void deleteEntity(Entity* entity); // Логика чуть изменится, см. ниже

	void setLandscape();
	void setObject();
	void setLight();
	void setNPC();
	void setMonster();
	void setInteractiveObjects();

	
	std::vector<std::unique_ptr<Entity>>     m_landscape;
    std::vector<std::unique_ptr<Entity>>     m_obj;
	std::vector<std::unique_ptr<ItemEntity>> m_items;
	std::vector<std::unique_ptr<Enemy>>  m_monsters;
	std::vector<std::unique_ptr<Enemy>>  m_deadMonsters;
	std::vector<std::unique_ptr<Character>>  m_npc;
	std::vector<std::unique_ptr<Entity>>     m_lightings;
	std::vector<std::unique_ptr<Entity>>     m_iObjects;


	// Зеркало целей для combat-системы. Пересобирайте после
	// изменения состава монстров (спавн волны, удаление трупа)
	std::vector<ICombatTarget*> getTargets() const;


	// Для Projectile тоже лучше сделать unique_ptr, если они тоже создаются через new
	//std::vector<std::unique_ptr<Projectile>> m_projectiles;
    // Возвращаем сырой указатель только для логики позиционирования, 
	// но храним внутри unique_ptr.
	
	//Entity* setEntity(std::unique_ptr<Entity>& entity, int tileX, int tileY);
	template <class T>
	Entity* setEntity(std::unique_ptr<T>& entity, int tileX, int tileY)
	{
		if (!entity) return nullptr;

		float worldX = kTileSize * tileX;
		float worldY = kTileSize * tileY;

		// Сдвиг для ландшафта
		if (entity->getType() == EntityType::type_landscape) {
			worldX -= 16.f;
		}

		entity->setPosition(sf::Vector2f(worldX, worldY));

		return entity.get(); // сырой указатель наружу, владение не трогаем
	}
	template <typename StorageT>
	bool setStorage(const sf::Vector2i& tilePos, const std::string& lootName);

private:
	SharedContext& m_context;
};
