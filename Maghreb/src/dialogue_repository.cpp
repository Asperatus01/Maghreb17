#include "ai/dialogue_repository.hpp"

#include <fstream>
#include <iostream>
#include <windows.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// JSON приходит в UTF-8, у нас wstring (UTF-16 под Windows) — конвертация на входе
static std::wstring toWide(const std::string& s)
{
	if (s.empty())
		return L"";

	// Первая итерация: узнаём необходимый размер (с запасом; возвращает 0 при ошибке)
	int size = MultiByteToWideChar(CP_UTF8, 0, s.c_str(),
		static_cast<int>(s.size()), nullptr, 0);
	if (size <= 0)
		return L"";

	// Вторая итерация: конвертируем в буфер нужного размера
	std::wstring result(static_cast<std::size_t>(size), L'\0');
	int written = MultiByteToWideChar(CP_UTF8, 0, s.c_str(),
		static_cast<int>(s.size()), &result[0], size);
	if (written <= 0)
		return L"";

	result.resize(static_cast<std::size_t>(written));
	return result;
}

bool DialogueRepository::load(const std::string& path)
{
	std::ifstream file(path);
	if (!file.is_open())
	{
		std::cerr << "[DLG-REPO] cannot open " << path << "\n";
		return false;
	}

	json root;
	try
	{
		file >> root;
	}
	catch (const json::parse_error& e)
	{
		std::cerr << "[DLG-REPO] parse error: " << e.what() << "\n";
		return false;
	}

	m_graphs.clear();

	for (auto it = root.begin(); it != root.end(); ++it)
	{
		DialogueGraph graph;
		graph.startId = toWide(it.value().value("start", ""));

		const json& nodes = it.value().at("nodes");
		for (auto n = nodes.begin(); n != nodes.end(); ++n)
		{
			DialogueNode node;
			node.text = toWide(n.value().value("text", ""));

			if (n.value().contains("options"))
			{
				for (const auto& o : n.value()["options"])
				{
					DialogueOption opt;
					opt.text = toWide(o.value("text", ""));
					opt.nextId = toWide(o.value("next", ""));
					node.options.push_back(std::move(opt));
				}
			}

			graph.nodes[toWide(n.key())] = std::move(node);
		}

		m_graphs[toWide(it.key())] = std::move(graph);
	}

	std::cerr << "[DLG-REPO] loaded " << m_graphs.size()
		<< " dialogues from " << path << "\n";
	return true;
}

const DialogueGraph* DialogueRepository::getGraph(const std::wstring& id) const
{
	auto it = m_graphs.find(id);
	return (it == m_graphs.end()) ? nullptr : &it->second;
}
