#pragma once

#include "panels/panel.hpp"
#include "registry/spell_registry.hpp"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class ItemEntity;

class ControlPanel : public Panel {
public:
	explicit ControlPanel(SharedContext& context);
	~ControlPanel() override;

	enum class Action : int { None, Char, Quests, Map, Menu, Inv, Spells };

	void onCreate() override; //РЕАЛИЗОВАНА
	bool handleClick(const sf::Vector2f& mousePos); // ЗАГЛУШКА
	void update(const sf::Vector2f& mousePos, const sf::Time dt) override; // РЕАЛИЗОВАНА
	void draw(sf::RenderTarget& target) const override; // РЕАЛИЗОВАНА

	sf::Sprite getSprite() const { return m_panelBoth; } 
	
	// Определяет на какую кнопку нажали в контрольной панели
	Action getActionUnderMouse(const sf::Vector2f& mouseScreenPos) const;

	// Иконка выбранного заклинания в слоте контрольной панели.
	// Путь пустой или заклинание невалидно — иконка не трогается
	void setSelectedSpellIcon(const std::string& path);

	ItemEntity* getHoveredCPItem() const { return m_hoveredCPItem; }

	// Управляем открытием и закрытием остальных панелей
	void performAction(Action action); // РЕАЛИЗОВАНА
	
	// Использование предмета контрольной панели. Предмет уже найден
	// обработчиком мыши; screenPos нужен для поиска ячейки.
	// true — предмет использован
	bool useItemsCP(const sf::Vector2i& screenPos, ItemEntity* item); // РЕАЛИЗОВАНА

	// Несём ли предмет над курсором?
	bool isCarrying() const { return m_globalEntity != nullptr; }

	// Подбор предмета из мира: владение переезжает из m_obj в инвентарь
	bool pickUpItemFromWorld(ItemEntity* item);

	// Взять предмет из ячейки: стереть из карты, освободить ячейку, поднять в руку.
    // Владение не меняется — предмет остаётся в m_carriedItems инвентаря
	void takeItemFromCP(ItemEntity* item);

	// Положить несомый предмет в свободную ячейку под курсором.
	// true — положили (можно звать SoundAddingItem внутри)
	bool placeItemCP(const sf::Vector2i& screenPos);

	// Добавить предмет в свободную ячейку (автоматически, без курсора)
	bool addItemToFreeCell(ItemEntity* entity);

	// Выбросить несомый предмет в мир рядом с игроком
	void dropCarriedItem();

	// Уничтожение предмета: ссылки гасим ДО стирания владения — инвариант класса
	void destroyCarriedItem(ItemEntity* item);

	void playItemSound(const ItemEntity* item) const;

	// Доступ к глобальному предмету
	ItemEntity* getGlobalEntity() const;
	void setGlobalEntity(ItemEntity* globalEntity);

	// Функции доступа к глобальному предмету
	ItemEntity* getHeldEntity() const { return m_globalEntity; }
	void        pickUpEntity(ItemEntity* entity) { m_globalEntity = entity; }

	// Отдаёт наружу предмет, который держали в руке, и очищает руку.
    // Возврат: указатель на бывший "держимый" предмет; если рука была пуста — nullptr.
    // Вызывающий обязан сам решить, что делать с предметом дальше
    // (разместить в ячейку, вернуть в мир и т.д.) — функция только отпускает.
	ItemEntity* releaseEntity() {
		auto* entity = m_globalEntity;   // запомнили, что держали
		m_globalEntity = nullptr;        // рука снова пуста
		return entity;                   // отдаём наружу
	}

	// Выбор заклинаний 
	void onSpellChosen(SpellId id); // РЕАЛИЗОВАНА 

private:
	struct PanelButton {
		sf::Sprite*  sprite = nullptr;  // оверлей нажатого состояния (фон панели уже содержит "поднятые")
		Action       action = Action::None;
		bool         hovered = false;  // курсор над кнопкой
		bool         pressed = false;  // зажата ЛКМ над кнопкой сейчас
	};
			
	void loadResources(); //РЕАЛИЗОВАНА
	void createCellsCP(); //РЕАЛИЗОВАНА
	void createPanelButton(); // РЕАЛИЗОВАНА

	
	
	void drawDrainedBulb(sf::RenderTarget& target, const sf::Sprite& bulbProto,
		float offsetX, int value, int maxValue) const; // РЕАЛИЗОВАНА
	// // Отрисовка предметов из ячеек контрольной панели
	void displayItems(sf::RenderTarget& target) const; // РЕАЛИЗОВАНА
	// Определение предмета в мире под курсором — вызывается из update
	void updateItemHover(const sf::Vector2f& mouseWorldPos); // РЕАЛИЗОВАНА
	// Описание предмета под курсором мыши
	void drawItemInfo(sf::RenderTarget& target) const; // РЕАЛИЗОВАНА

	// Отрисовка предмета, взятого из инвентаря, рядом с указателем
	void drawCarriedItem(sf::RenderTarget& target) const;
		
	bool m_displayInventory = false;

	// Варианты фона: полный, неполные HP и MP, только HP, только MP.
	// Текстуры живут в кэше AssetManager — спрайты лишь ссылаются на них.
	sf::Sprite m_panel;
	sf::Sprite m_panelBoth;
	sf::Sprite m_panelLeft;
	sf::Sprite m_panelRight;
	sf::Sprite m_bulbLeft;    // оверлей пустой части колбы жизни
	sf::Sprite m_bulbRight;   // оверлей пустой части колбы маны

	// Оверлеи нажатых состояний кнопок
	sf::Sprite m_char;
	sf::Sprite m_quests;
	sf::Sprite m_map;
	sf::Sprite m_menu;
	sf::Sprite m_inv;
	sf::Sprite m_spells;

	// Зона заклинаний: отображает иконку выбранного заклинания.
	// Пока не выбрано — рисуется пустая иконка/заглушка.
	SpellId    m_selectedSpell = SpellId::None;   // временно здесь; позже переедет в Player
	sf::Sprite  m_spellIconSprite;
	std::string m_spellIconPath;   // текущий путь, чтобы не перезагружать ту же текстуру

	std::vector<PanelButton> m_buttons;

	// Информационный текст панели
	sf::Text m_information;

	sf::Text m_counter;

	// Предмет под курсором: ячейка панели или объект в мире
	const ItemEntity* m_hoveredItem = nullptr;

	// Предмет в ячейке панели под курсором (неконстантный)
	ItemEntity* m_hoveredCPItem = nullptr;   
    
	// Глобальная сущность (предмет на курсоре)
	ItemEntity* m_globalEntity = nullptr;
};
