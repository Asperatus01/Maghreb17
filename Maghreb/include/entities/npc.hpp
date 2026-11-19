// entities/npc.hpp
#pragma once

#include <string>
#include <vector>
#include "entities/character.hpp"
#include "ai/dialogue_system.hpp"
#include "ai/trade_system.hpp"

class Rumor; // если у тебя слухи уже описаны структурой — подключи её хедер

class NPC : public Character
{
public:
	enum Role
	{
		RoleNone = 0,
		RoleTalker = 1 << 0, // разговаривает
		RoleTrader = 1 << 1, // торгует
		RoleInformant = 1 << 2  // рассказывает о регионе
	};

	explicit NPC(SharedContext& context);
	~NPC() override = default;

	bool isNpc() const override { return true; }

	void update(sf::Time dt) override;
	void draw(sf::RenderTarget& target) const override;
	void interact() override;

	// --- Конфигурация: выставляется при спавне ---
	bool hasRole(int role) const { return (m_role & role) != 0; }
	void setRole(int role) { m_role = role; }

	void setName(const std::wstring& name) { m_name = name; } // член из Character
	void setProfession(const std::wstring& profession) { m_profession = profession; }
	void setDialogueId(const std::wstring& id) { m_dialogueId = id; }
	void setRumors(const std::vector<std::wstring>& rumors) { m_rumors = rumors; }
	void setStock(const std::vector<TradeSystem::Item>& stock) { m_trade.setStock(stock); }

private:
	DialogueSystem m_dialogue;
	TradeSystem    m_trade;
	SharedContext  m_context;

	int                        m_role = RoleTalker;
	std::wstring               m_profession;
	std::wstring               m_dialogueId;
	std::vector<std::wstring>  m_rumors;
	std::size_t                m_rumorIndex = 0;
};
