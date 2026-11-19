// entities/npc.cpp
#include "entities/npc.hpp"

#include <iostream>

NPC::NPC(SharedContext& context)
	: Character(context), m_context(context)
{
	m_type = EntityType::type_npc;
	m_collision = true; // NPC БЛОКИРУЮТ движение: упор в него — триггер диалога
}

void NPC::update(sf::Time dt)
{
	Character::update(dt); // анимация покоя живёт в базе
	// NPC не двигаются: tryMove не вызываем
}

void NPC::draw(sf::RenderTarget& target) const
{
	Character::draw(target);
}

void NPC::interact()
{
	// Приоритет: торговля → свежий слух → обычный диалог
	if (hasRole(RoleTrader))
	{
		m_trade.open(m_context);
		return;
	}

	if (hasRole(RoleInformant) && m_rumorIndex < m_rumors.size())
	{
		// Слух упаковываем в одиоузловой граф и показываем как обычную реплику
		DialogueGraph rumorGraph;
		rumorGraph.startId = L"rumor";

		DialogueNode node;
		node.text = m_rumors[m_rumorIndex];
		node.options.push_back({ L"Понял.", L"" });
		rumorGraph.nodes[L"rumor"] = node;

		m_dialogue.start(m_context, m_name, rumorGraph);
		++m_rumorIndex;
		return;
	}

	if (hasRole(RoleTalker))
		m_dialogue.startById(m_context, m_name, m_dialogueId);
}
