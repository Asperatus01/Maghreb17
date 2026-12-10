// shared_context.hpp
#pragma once
#define DEBUG_DRAW_HITBOX  

#include <SFML/Graphics.hpp>

// Forward declarations Ч разрываем циклы включений
class Window;
class TileManager;
class EventManager;
//class StateManager;
class CollisionChecker;
class PathFinder;
class Player;
class AssetSetter;
class ControlPanel;
class MouseHandler;
class MusicPlayer;
class SoundPlayer;
class AnimationHolder;
class Inventory;
class CharacterPanel;
class SpellsPanel;
class MissileManager;
class SpellManager;
// ƒиалог
class DialogueSystem; // forward
class DialogueRepository;
class TradeSystem;    // forward



class SharedContext {
public:
	SharedContext()
		: m_windowPtr(nullptr)
		, m_view(nullptr)
		, m_tileManagerPtr(nullptr)
		, m_eventManagerPtr(nullptr)
		//, m_stateManagerPtr(nullptr)
		, m_checkerPtr(nullptr)
		, m_pathFinderPtr(nullptr)
		, m_playerPtr(nullptr)
		, m_assetSetterPtr(nullptr)
		, m_controlPanelPtr(nullptr)
		, m_inventoryPtr(nullptr)
		, m_characterPanelPtr(nullptr)
		, m_spellsPanelPtr(nullptr)
		, m_mouseHandlerPtr(nullptr)
		, m_musicPlayerPtr(nullptr)
		, m_soundPlayerPtr(nullptr)
		, m_missileMgrPtr(nullptr)
		, m_spellMgrPtr(nullptr)
		, m_renderWindowPtr(nullptr)
		, m_debugMode(false)
		, m_currentMap(0)
		, m_maxMap(10)
	    , m_fontPtr(nullptr) {}

	// Ќ≈владеющие указатели (сырые): SharedContext не владеет объектами,
	// он только хранит ссылки на них. ”далением занимаетс€ Game.
	Window*                  m_windowPtr;
	sf::RenderWindow*        m_renderWindowPtr;      // Ќ≈владеющий указатель на RenderWindow внутри Window
	sf::View*                m_view = nullptr;
	TileManager*             m_tileManagerPtr;
	EventManager*            m_eventManagerPtr;
	//StateManager*           m_stateManagerPtr;
	CollisionChecker*        m_checkerPtr;
	PathFinder*              m_pathFinderPtr;
	Player*                  m_playerPtr;
	AssetSetter*             m_assetSetterPtr;
	ControlPanel*            m_controlPanelPtr;
	Inventory*               m_inventoryPtr;
	CharacterPanel*          m_characterPanelPtr;
	SpellsPanel*             m_spellsPanelPtr;
	MouseHandler*            m_mouseHandlerPtr;
	MusicPlayer*             m_musicPlayerPtr;
	SoundPlayer*             m_soundPlayerPtr;
	MissileManager*          m_missileMgrPtr;
	SpellManager*            m_spellMgrPtr;
	sf::Font*                m_fontPtr;

	void toggleDebugMode() {
		m_debugMode = !m_debugMode;
	}

	sf::Vector2u windowSize() const
	{
		return m_renderWindowPtr ? m_renderWindowPtr->getSize()
			: sf::Vector2u(800, 600); // на случай вызова до создани€ окна
	}

	// ѕубличные флаги и счЄтчики (дл€ удобства доступа без геттеров в прототипе)
	mutable bool m_debugMode;
	int  m_currentMap;
	int  m_maxMap;
	bool m_inDialogue = false; // игрок заморожен, пока открыт диалог или торговл€
	DialogueRepository* m_dialogueRepoPtr = nullptr;
};
