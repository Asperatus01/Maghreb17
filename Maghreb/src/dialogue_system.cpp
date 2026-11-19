// ai/dialogue_system.cpp
#include "ai/dialogue_system.hpp"
#include "main/shared_context.hpp"
#include "ai/dialogue_repository.hpp"
#include <iostream>

// ai/dialogue_system.hpp Ч дополнить р€дом с class SharedContext;
class DialogueRepository;


void DialogueSystem::start(SharedContext& context, const std::wstring& speaker,
	const DialogueGraph& graph)
{
	if (graph.nodes.empty() || graph.nodes.count(graph.startId) == 0)
	{
		std::wcerr << L"[DLG] broken graph for: " << speaker << L"\n";
		return;
	}

	m_context = &context;
	m_speaker = speaker;
	m_graph = &graph;
	m_active = true;

	showNode(graph.startId);

	if (m_context)
		m_context->m_inDialogue = true; // заморозка игрока

	std::wcerr << L"[DLG] started: " << speaker << L"\n";
}

void DialogueSystem::startById(SharedContext& context, const std::wstring& speaker,
	const std::wstring& dialogueId)
{
	DialogueRepository* repo = context.m_dialogueRepoPtr;
	const DialogueGraph* graph = repo ? repo->getGraph(dialogueId) : nullptr;
	if (!graph)
	{
		std::wcerr << L"[DLG] no dialogue: " << dialogueId << L"\n";
		return;
	}

	start(context, speaker, *graph);
}

void DialogueSystem::showNode(const std::wstring& id)
{
	m_currentId = id;
}

void DialogueSystem::advance()
{
	if (!m_active || !m_graph)
		return;

	auto it = m_graph->nodes.find(m_currentId);
	if (it != m_graph->nodes.end() && it->second.options.empty())
		close();
}

void DialogueSystem::choose(std::size_t optionIndex)
{
	if (!m_active || !m_graph)
		return;

	auto it = m_graph->nodes.find(m_currentId);
	if (it == m_graph->nodes.end())
		return;

	const std::vector<DialogueOption>& options = it->second.options;
	if (optionIndex >= options.size())
		return;

	const std::wstring& next = options[optionIndex].nextId;
	if (next.empty())
	{
		close();
		return;
	}

	if (m_graph->nodes.count(next))
		showNode(next);
	else
		close(); // бита€ ссылка в данных Ч закрываемс€, не падаем
}

void DialogueSystem::update()
{
	if (!m_active)
		return;

	int space = sf::Keyboard::isKeyPressed(sf::Keyboard::Space) ? 1 : 0;
	if (space && !m_prevSpace)
	{
		auto it = m_graph->nodes.find(m_currentId);
		if (it == m_graph->nodes.end())
		{
			close();
			return;
		}

		if (it->second.options.empty())
			advance();
		else
			choose(0); // пока первый вариант как Ђподтвердитьї; меню выбора Ч следующим шагом
	}
	m_prevSpace = space;
}

void DialogueSystem::close()
{
	m_active = false;
	m_graph = nullptr;
	m_currentId.clear();

	if (m_context)
		m_context->m_inDialogue = false;

	std::cerr << "[DLG] closed\n";
}

// ai/dialogue_system.cpp
void DialogueSystem::draw(sf::RenderTarget& target)
{
	if (!m_active || !m_graph || !m_context || !m_context->m_fontPtr)
		return;

	auto it = m_graph->nodes.find(m_currentId);
	if (it == m_graph->nodes.end())
		return;

	const DialogueNode& node = it->second;

	const sf::Vector2u size = target.getSize();
	const float boxH = 150.f;
	const float margin = 24.f;

	sf::RectangleShape box({ static_cast<float>(size.x) - margin * 2.f, boxH });
	box.setPosition(margin, static_cast<float>(size.y) - boxH - margin);
	box.setFillColor(sf::Color(20, 20, 25, 220));
	box.setOutlineThickness(2.f);
	box.setOutlineColor(sf::Color(200, 180, 120));
	target.draw(box);

	const sf::Font& font = *m_context->m_fontPtr;

	sf::Text speaker(m_speaker, font, 18);
	speaker.setPosition(box.getPosition() + sf::Vector2f(14.f, 10.f));
	speaker.setFillColor(sf::Color(240, 210, 140));
	target.draw(speaker);

	sf::Text line(node.text, font, 20);
	line.setPosition(box.getPosition() + sf::Vector2f(14.f, 42.f));
	line.setFillColor(sf::Color::White);

	// ƒлинную реплику ужимаем, пока влезает в плашку
	{
		const float maxWidth = box.getSize().x - 28.f;
		unsigned int charSize = 20;
		while (line.getGlobalBounds().width > maxWidth && charSize > 12)
			line.setCharacterSize(--charSize);
	}
	target.draw(line);

	// ¬арианты ответа Ч списком
	float optY = box.getPosition().y + 84.f;
	for (std::size_t i = 0; i < node.options.size(); ++i)
	{
		sf::Text opt(node.options[i].text, font, 16);
		opt.setPosition(box.getPosition() + sf::Vector2f(28.f, optY));
		opt.setFillColor(sf::Color(180, 200, 230));
		target.draw(opt);
		optY += 22.f;
	}

	sf::Text hint(node.options.empty() ? L"Space Ч далее" : L"Space Ч продолжить",
		font, 14);
	hint.setPosition(box.getPosition() + sf::Vector2f(
		box.getSize().x - 150.f, boxH - 26.f));
	hint.setFillColor(sf::Color(140, 140, 140));
	target.draw(hint);
}
