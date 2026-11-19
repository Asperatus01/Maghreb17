// ai/trade_system.cpp
#include "ai/trade_system.hpp"
#include "main/shared_context.hpp"
#include "entities/player.hpp"
#include <iostream>

void TradeSystem::open(SharedContext& context)
{
	m_context = &context;
	m_active = true;
	m_context->m_inDialogue = true; // та же заморозка, что и у диалога
	std::cerr << "[TRADE] opened\n";
}

void TradeSystem::close()
{
	m_active = false;
	if (m_context)
		m_context->m_inDialogue = false;
}

bool TradeSystem::tryBuy(std::size_t index, Player& player)
{
	/*if (index >= m_stock.size())
		return false;

	Item& item = m_stock[index];
	if (item.count == 0)
		return false;

	if (player.getGold() < item.price)
	{
		std::cerr << "[TRADE] not enough gold\n";
		return false;
	}

	player.spendGold(item.price);
	player.addItem(item.name);
	--item.count;

	std::wcerr << L"[TRADE] bought: " << item.name << L"\n";*/
	return true;
}

void TradeSystem::draw(sf::RenderWindow& /*window*/)
{
	if (!m_active)
		return;
	// Плашка со списком m_stock — следующим шагом, вместе с меню NPC
}
