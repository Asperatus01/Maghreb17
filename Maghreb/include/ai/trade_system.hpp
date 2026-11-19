// ai/trade_system.hpp
#pragma once

#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

class SharedContext;
class Player;

class TradeSystem
{
public:
	struct Item
	{
		std::wstring name;
		int price = 0;
		int count = 1;
	};

	void setStock(std::vector<Item> stock) { m_stock = std::move(stock); }
	const std::vector<Item>& getStock() const { return m_stock; }

	void open(SharedContext& context);
	void close();
	bool isActive() const { return m_active; }

	bool tryBuy(std::size_t index, Player& player); // проверяет золото, передаёт предмет

	void draw(sf::RenderWindow& window); // полный UI — следующим шагом

private:
	SharedContext* m_context = nullptr;
	bool m_active = false;
	std::vector<Item> m_stock;
};

