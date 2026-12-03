#pragma once

#include "main/shared_context.hpp"
#include "entities/entity.hpp"
#include "objects/item_entity.hpp"
#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <vector>
#include <memory>

class Player;

class Inventory {
public:
	struct Cell {
		Cell() = default;
		Cell(int x, int y) : m_cellRect(x, y, 28, 29) {}
		Cell(int x, int y, int w, int h) : m_cellRect(x, y, w, h) {}
		Cell(sf::Vector2i pos) : m_cellRect(pos.x, pos.y, 28, 29) {}

		sf::IntRect m_cellRect;
		bool m_free = true;
	};

	explicit Inventory(SharedContext& context);
	~Inventory() = default;   // все ячейки — значения, ручное освобождение не нужно

	void onCreate();

	// Файловый хелпер: удаляет предмет из владеющего вектора по индексу.
    // Карты и m_globalEntity хранят только указатели-индексы — актуальность
    // их записей обеспечивают вызывающие функции.
	void eraseFromOwned(ItemEntity* item);

	// Владение предметами
	// Фабрика: создаёт предмет из реестра и забирает владение классу.
	// Возвращает сырой указатель только как индекс для карт.
	ItemEntity* createItem(const std::string& name);
	// Забирает владение предметом из мира, возвращает индекс для карт
	ItemEntity* adoptItem(std::unique_ptr<ItemEntity> item);

	// Поиск по типу
	bool findWeapon(EntityType type) const;
	bool findCloseCombatWeapons(EntityType type) const;
	bool findArmor(EntityType type) const;

	// Первоначальное заполнение
	void setItems();
	bool pickUpFromWorld(ItemEntity* item);
	bool setInventory(ItemEntity* item);
	bool tryEquipItem(ItemEntity* item);                 // бывшая setCurrentItems
	bool placeCash(ItemEntity* item);
	bool setCurrentEquipment(ItemEntity* item, Cell* cell);
	// Проверяет, подходит ли предмет для указанной ячейки экипировки
	bool checkCorrespondenceCells(const ItemEntity* item, const Cell* cell) const;
	// Проверяет, соответствие характеристик игрока предмету экипировки
	bool canPlaceItem(ItemEntity* item) const;
	// Обновляет «тень» двуручного оружия в ячейке щита
	void setTwoHandedWeapons(ItemEntity* item, bool add);

	// Размещение в ручном режиме
	bool manageCurrentItems(ItemEntity* item, Cell* cell);
	// Добавляет предметы в ячейки экипировки
	bool addToCell(ItemEntity* item, Cell* cell);
	// Размещает предмет в ячейке без проверок: вызывающий гарантирует,
    // что проверки уже пройдены (или они не нужны по логике вызова)
	bool releaseItem(ItemEntity* item, Cell* cell);
	// Добавляем предметы в общие ячейки
	bool addToSharedCell(ItemEntity* item, Cell* cell);
	// Свободны ли все клетки следа (rows x cols) с якорем в (row, col)
	bool canPlaceFootprint(int row, int col, int rows, int cols) const;
	// Занять или освободить все клетки следа. free=true — когда будем убирать предмет из инвентаря
	void occupyFootprint(int row, int col, int rows, int cols, bool free);
	// Размер следа предмета в клетках по m_neededCells.
    // Возвращает false для неизвестных значений
	bool getFootprintSize(int neededCells, int& rows, int& cols) const;
	// Освобождает след предмета по rect'у из карты: якорь — клетка,
    // совпадающая по левому верхнему углу
	void clearFootprint(const sf::IntRect& footprintRect, const ItemEntity* item);
	// Автоматическое размещение предмета в общей сетке: ищет первое свободное
    // место нужного размера сверху-слева. Мышь не проверяется — вызывается,
    // когда предмет подбирается из мира, а не раскладывается игроком вручную.
	bool autoAdditionToSharedCells(ItemEntity* item);
	// Автоматичеки убирает щит, если берётся двуручное оружие
	void rearrangeItem(ItemEntity* item);
	// Ищет ячейки под курсором
	Cell* findCellUnderCursor(const sf::Vector2i& mousePos);
	
	// Использование и информация
	ItemEntity* getInfoIP() const;
	// Использование предметов инвентаря
	void useItemIP(const sf::Vector2i& mousePos);
	// Определяет что ячейка относится к экипировке
	bool isEquipmentCell(const Cell* cell) const;
	// Настройка инвентаря (взять / положить / выбросить)
	void setupInventoryIP(const sf::Vector2i& mousePos);
	void storageAccess() {}

	// Работа с кошельком
	bool addGold(int amount);
	bool spendGold(int amount);
	int getGold() const { return m_cash ? m_cash->getAmount() : 0; }


	void toggle();
	bool isOpen() const { return m_isOpen; }
	const sf::Sprite& getPanelSprite() const { return m_sprite; }
	void render();

	sf::IntRect getPanelRect() const;   // для «съесть клик» в handleLeftClick
	sf::Sprite& getSprite() { return m_sprite; }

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

	// Карта панели инвентаря: инвентарь определяет, куда отправить предмет,
	// панель исполняет операции над своими ячейками
	std::unordered_map<ItemEntity*, sf::IntRect> m_inventoryPanelMap;

	// Карта командной панели: инвентарь определяет, куда отправить предмет,
	// панель исполняет операции над своими ячейками
	std::unordered_map<ItemEntity*, sf::IntRect> m_controlPanelMap;

	// Единственный владелец всех предметов инвентаря: лежащих в ячейках
	// и несомых рукой. Указатели в картах и m_globalEntity — только индексы.
	std::vector<std::unique_ptr<ItemEntity>> m_ownedItems;

	int m_maxRowIP = 4;
	int m_maxColIP = 10;

	// Ячейки инвентаря — значения вместо указателей
	std::vector<std::vector<Cell>> m_cellIP;

	//int m_maxColCP = 8;
	std::vector<Inventory::Cell> m_cellCP;

	// Слоты снаряжения — тоже значения
	Cell m_weaponsCell;
	Cell m_shieldCell;
	Cell m_helmetCell;
	Cell m_armorCell;
	Cell m_amuletCell;
	Cell m_leftRingCell;
	Cell m_rightRingCell;

	bool m_largeCursorInstalled = false;

protected:
	// Мост из снаряжения игрока (Entity*) в предметный интерфейс Inventory.
	// Здесь параметр честно зовётся entity — это базовый Entity,
	// а не предмет.
	static ItemEntity* asItem(Entity* entity) {
		return dynamic_cast<ItemEntity*>(entity);
	}

	//int m_maxColCP = 8; // (удалено отсюда — было продублировано)
	void createCellsIP();
	void drawLargeCursor(Entity& entity) {}

	SharedContext& m_context;
	sf::Vector2i m_screenCoord{ 0, 0 };

	bool m_rightMousePrev = false;
	bool m_leftMousePrev = false;

	sf::Text m_information;
	bool m_isOpen = false;      // открыта-закрыта панель
	sf::Text m_counter;         // счётчик предметов в стопке
	ItemEntity* m_cash = nullptr;   // создаётся в setItems
	
	// Переменные для отрисовки панели
	sf::Texture m_texture;      // res/inventory/inventory.png
	sf::Sprite m_sprite;
	sf::FloatRect m_panelRect;  // габариты картинки в экранных координатах
};
