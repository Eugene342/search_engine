#include "ConverterJSON.h"
#include "InvertedIndex.h"
#include "SearchServer.h"
#include <iostream>
#include <vector>
#include <utility>

int main()
{
	try
	{
		ConverterJSON conv;

		// прочитать конфиг и файлы
		auto docs = conv.GetTextDocuments();

		// построить индекс
		InvertedIndex idx;
		idx.UpdateDocumentBase(std::move(docs));

		// получить запросы и лимит выдачи
		auto requests = conv.GetRequests();
		const int limit = conv.GetResponsesLimit();

		// поиск (учитываем max_responses из config.json)
		SearchServer srv(idx, static_cast<size_t>(limit > 0 ? limit : 5));
		auto all = srv.search(requests);

		// запись ответов в answers.json
		// конвертация RelativeIndex -> pair<int,float>
		std::vector<std::vector<std::pair<int, float>>> out;
		out.reserve(all.size());
		for (const auto& v : all)
		{
			std::vector<std::pair<int, float>> one;
			one.reserve(v.size());
			for (const auto& r : v)
			{
				one.emplace_back(static_cast<int>(r.doc_id), r.rank);
			}
			one.shrink_to_fit();
			out.push_back(std::move(one));
		}
		conv.putAnswers(out);
	}

	catch (const std::exception& ex)
	{
		std::cerr << ex.what() << std::endl;
		return 1;
	}
	return 0;
}





