#pragma once

#include "panels/panel.hpp"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "panels/spells.hpp"

class Entity;

class ControlPanel : public Panel {
public:
	explicit ControlPanel(SharedContext& context);
	~ControlPanel() override;


	void onCreate() override; //РЕАЛИЗОВАНА
	bool handleClick(const sf::Vector2f& mousePos); // ЗАГЛУШКА
	void update(const sf::Vector2f& mousePos, const sf::Time dt) override; // РЕАЛИЗОВАНА
	void draw(sf::RenderTarget& target) const override; // РЕАЛИЗОВАНА

private:
	enum class Action : int { None, Char, Quests, Map, Menu, Inv, Spells };
	
	struct PanelButton {
		sf::Sprite* sprite = nullptr;  // оверлей нажатого состояния (фон панели уже содержит "поднятые")
		Action       action = Action::None;
		bool         hovered = false;  // курсор над кнопкой
		bool         pressed = false;  // зажата ЛКМ над кнопкой сейчас
	};
	
	
	void loadResources(); //РЕАЛИЗОВАНА
	void createPanelButton(); // РЕАЛИЗОВАНА
	void performAction(Action action); // РЕАЛИЗОВАНА
	void onSpellChosen(SpellId id); // РЕАЛИЗОВАНА заглушка
	void drawDrainedBulb(sf::RenderTarget& target, const sf::Sprite& bulbProto,
		float offsetX, int value, int maxValue) const; // РЕАЛИЗОВАНА
	
	void displayItems();
	void getInfo(std::vector<Entity*>& entityVec);
	void getInfoCP();
	void useItemsCP();
	void setupInventoryCP();

	void soundTakingItem(Entity* entity);
	void soundAddingItem(Entity* entity);
	void addToCell(Entity* entity, int i);

	Entity* getGlobalEntity() const;
	void setGlobalEntity(Entity* globalEntity);
	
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
	sf::Sprite m_spellIcon;
	sf::FloatRect m_spellIconZone;                // Зона для заклинаний
	SpellId    m_selectedSpell = SpellId::None;   // временно здесь; позже переедет в Player
	bool       m_spellMenuOpen = false;           // заглушка состояния панели выбора

	std::vector<PanelButton> m_buttons;

	// Информационный текст панели
	sf::Text m_information;
    
	// Глобальная сущность (предмет на курсоре)
	Entity* m_globalEntity = nullptr;

};
