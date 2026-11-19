#pragma once

#include <map>
#include <string>
#include "ai/dialogue_system.hpp"

// Хранит все диалоги, загруженные из JSON-файла.
// Не владеет логикой показа: только данные по ключу.
class DialogueRepository
{
public:
	// Грузит все диалоги из файла. false — файл не открылся или битый.
	bool load(const std::string& path);

	// Диалог по ключу; nullptr, если такого нет
	const DialogueGraph* getGraph(const std::wstring& id) const;

private:
	std::map<std::wstring, DialogueGraph> m_graphs;
};

