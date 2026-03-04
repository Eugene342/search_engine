#include "SearchServer.h"
#include <algorithm>
#include <unordered_set>
#include <sstream>

// уникализируем слова запроса, сохраняя порядок первого появления
static std::vector<std::string> uniqueWords(const std::string& text)
{
    std::istringstream iss(text);
    std::string w;
    std::unordered_set<std::string> seen;
    std::vector<std::string> out;
    while (iss >> w)
    {
        if (seen.insert(w).second) out.push_back(w);
    }
    return out;
}

// пересечение postings с суммированием частот: acc ∩ cur
static std::vector<std::pair<size_t, size_t>>
intersectAndAccumulate(const std::vector<std::pair<size_t, size_t>>& acc, const std::vector<Entry>& cur)
{
    std::vector<std::pair<size_t, size_t>> next;
    next.reserve(std::min(acc.size(), cur.size()));
    size_t i = 0, j = 0;
    while (i < acc.size() && j < cur.size())
    {
        if (acc[i].first == cur[j].doc_id)
        {
            next.emplace_back(acc[i].first, acc[i].second + cur[j].count);
            ++i; ++j;
        }
        else if (acc[i].first < cur[j].doc_id)
        {
            ++i;
        }
        else
        {
            ++j;
        }
    }
    return next;
}

std::vector<std::vector<RelativeIndex>> SearchServer::search(const std::vector<std::string>& queries_input)
{
    std::vector<std::vector<RelativeIndex>> all_results;
    all_results.reserve(queries_input.size());

    for (const auto& query : queries_input)
    {
        // pазбиваем на уникальные слова
        auto words = uniqueWords(query);
        if (words.empty())
        {
            all_results.emplace_back();
            continue;
        }

        // получаем postings для каждого слова
        struct TermData
        {
            std::string w;
            std::vector<Entry> postings;
        };
        std::vector<TermData> terms;
        terms.reserve(words.size());
        bool any_empty = false;
        for (const auto& w : words)
        {
            auto postings = _index.GetWordCount(w); // ожидается отсортированность по doc_id
            if (postings.empty())
            {
                any_empty = true;
                break;
            }
            terms.push_back(TermData{ w, std::move(postings) });
        }
        if (any_empty || terms.empty())
        {
            all_results.emplace_back(); // нет документов, содержащих все слова
            continue;
        }

        // сортируем слова по редкости (по возрастанию длины postings)
        std::sort(terms.begin(), terms.end(), [](const TermData& a, const TermData& b)
            {
                if (a.postings.size() != b.postings.size())
                    return a.postings.size() < b.postings.size();
                return a.w < b.w; // детерминированность при равенстве
            });

        // пересекаем документы, суммируя частоты только для пересечений
        std::vector<std::pair<size_t, size_t>> acc; // (doc_id, sum_count)
        acc.reserve(terms.front().postings.size());
        for (const auto& e : terms.front().postings)
        {
            acc.emplace_back(e.doc_id, e.count);
        }
        for (size_t t = 1; t < terms.size() && !acc.empty(); ++t)
        {
            acc = intersectAndAccumulate(acc, terms[t].postings);
        }
        if (acc.empty())
        {
            all_results.emplace_back();
            continue;
        }

        // нормализация рангов в [0;1] и сортировка по рангу
        size_t max_abs = 0;
        for (const auto& p : acc) max_abs = std::max(max_abs, p.second);
        std::vector<RelativeIndex> res;
        res.reserve(acc.size());
        for (const auto& p : acc)
        {
            RelativeIndex ri;
            ri.doc_id = p.first;
            ri.rank = max_abs ? static_cast<float>(static_cast<double>(p.second) / static_cast<double>(max_abs)) : 0.0f;
            res.push_back(ri);
        }
        std::sort(res.begin(), res.end(), [](const RelativeIndex& a, const RelativeIndex& b)
            {
                if (a.rank != b.rank) return a.rank > b.rank;
                return a.doc_id < b.doc_id;
            });

        // ограничение top-N по настройке
        if (res.size() > max_responses_)
        {
            res.resize(max_responses_);
        }
        all_results.push_back(std::move(res));
    }
    return all_results;
}
