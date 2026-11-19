#pragma once

#include <string>
#include <vector>
#include <map>
#include <SFML/Graphics.hpp>

class SharedContext;

// Реплика-вариант: что выбирает игрок и куда ведёт
struct DialogueOption
{
	std::wstring text;    // текст варианта
	std::wstring nextId;  // id следующего узла; L"" — конец диалога
};

// Узел диалога: реплика NPC и варианты ответа
struct DialogueNode
{
	std::wstring text;                   // реплика NPC
	std::vector<DialogueOption> options; // пусто — только «Space — далее»
};

// Диалог как граф: стартовый узел + все узлы по id
struct DialogueGraph
{
	std::wstring startId;                       // первый узел
	std::map<std::wstring, DialogueNode> nodes; // узлы по id
};

class DialogueSystem
{
public:
	DialogueSystem() = default;

	bool isActive() const { return m_active; }

	// Старт по готовому графу (например, слух информанта)
	void start(SharedContext& context, const std::wstring& speaker,
		const DialogueGraph& graph);

	// Старт по ключу из репозитория диалогов
	void startById(SharedContext& context, const std::wstring& speaker,
		const std::wstring& dialogueId);

	void advance();                        // закрытие узла без вариантов
	void choose(std::size_t optionIndex);  // переход по выбранному варианту

	void update();  // ввод: Space — далее / подтвердить первый вариант
	void draw(sf::RenderTarget& target);

private:
	void showNode(const std::wstring& id);
	void close();

	SharedContext* m_context = nullptr;
	bool m_active = false;

	std::wstring        m_speaker;          // имя говорящего (плашка)
	const DialogueGraph* m_graph = nullptr; // граф из репозитория: НЕ владеем
	std::wstring        m_currentId;        // текущий узел

	int m_prevSpace = 0; // состояние Space с прошлого кадра
};
