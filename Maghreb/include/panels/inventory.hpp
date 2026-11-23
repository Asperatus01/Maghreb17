#pragma once

#include "main/shared_context.hpp"
#include "entities/entity.hpp"
#include "objects/item_entity.hpp"
#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <vector>

class Player;

class Inventory {
public:
	struct Cell {
		Cell() = default;
		Cell(int x, int y) : m_cellRect(x, y, 28, 29) {}
		Cell(sf::Vector2i pos) : m_cellRect(pos.x, pos.y, 28, 29) {}

		sf::IntRect m_cellRect;
		bool m_free = true;
	};

	explicit Inventory(SharedContext& context);
	~Inventory();

	void onCreate();

	// Поиск по типу
	bool findWeapon(EntityType type) const;
	bool findCloseCombatWeapons(EntityType type) const;
	bool findArmor(EntityType type) const;

	// Первоначальное заполнение
	void setItems();
	bool setInventory(ItemEntity* entity);
	bool setCurrentItems(ItemEntity* entity);
	bool setCurrentEquipment(ItemEntity* entity, Cell* cell);
	bool checkCorrespondenceCells(ItemEntity* entity, Cell* cell) const;
	bool canPlaceItem(ItemEntity* entity) const;
	void setTwoHandedWeapons(ItemEntity* entity, bool add);

	// Размещение в ручном режиме
	bool manageCurrentItems(ItemEntity* entity);
	bool addToCell(ItemEntity* entity, Cell* cell);
	bool releaseItem(ItemEntity* entity, Cell* cell);
	bool addToSharedCell(ItemEntity* entity);
	bool autoAdditionToSharedCells(ItemEntity* entity);
	void rearrangeItem(ItemEntity* entity);

	// Использование и информация
	void getInfoIP();
	void useItemIP();
	void setupInventoryIP();
	void storageAccess() {}

	// Удаление изношенных предметов
	void deleteUsedItems();

	void update();

	// Шаблон: ключ по значению
	template<typename V>
	ItemEntity* getKey(std::unordered_map<ItemEntity*, V>& map, V value) {
		for (auto& [key, val] : map) {
			if (val == value) return key;
		}
		return nullptr;
	}

	// Данные
	std::unordered_map<ItemEntity*, sf::IntRect> m_inventoryPanelMap;
	std::unordered_map<ItemEntity*, sf::IntRect> m_controlPanelMap;

	// Сырые указатели в m_controlPanelMap — только индексы, владельцем всегда этот вектор
	std::vector<std::unique_ptr<Entity>> m_carriedItems;

	int m_maxRowIP = 4;
	int m_maxColIP = 10;
	std::vector<std::vector<Cell*>> m_cellIP;

	//int m_maxColCP = 8;
	std::vector<Inventory::Cell> m_cellCP;

	bool m_largeCursorInstalled = false;

protected:
	Cell* m_weaponsCell = nullptr;
	Cell* m_shieldCell = nullptr;
	Cell* m_helmetCell = nullptr;
	Cell* m_armorCell = nullptr;
	Cell* m_amuletCell = nullptr;
	Cell* m_leftRingCell = nullptr;
	Cell* m_rightRingCell = nullptr;

private:
	// Мост из снаряжения игрока (Entity*) в предметный интерфейс Inventory
	static ItemEntity* asItem(Entity* entity) {
		return dynamic_cast<ItemEntity*>(entity);
	}

	//void createCellsCP();
	void createCellsIP();
	void drawLargeCursor(Entity& entity) {}

	SharedContext& m_context;
	sf::Vector2i m_screenCoord{ 0, 0 };

	sf::Text m_information;
};
