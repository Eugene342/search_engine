#include "InvertedIndex.h"
#include <unordered_map>
#include <thread>
#include <algorithm>
#include <cctype>
#include <sstream>

// разбор на слова: разделение по пробелам.
// по ТЗ слова — строчные латинские буквы, разделены пробелами.
static std::vector<std::string> splitWords(const std::string& text)
{
    std::vector<std::string> result;
    result.reserve(256);

    std::string cur;
    cur.reserve(32);

    for (char ch : text)
    {
        if (std::isspace(static_cast<unsigned char>(ch)))
        {
            if (!cur.empty())
            {
                result.push_back(cur);
                cur.clear();
            }
        }
        else
        {
            // по ТЗ уже нижний регистр; оставим как есть
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) result.push_back(cur);

    return result;
}

// полная переиндексация : замена набора документов и перестроение инвертированного индекса с нуля.
void InvertedIndex::UpdateDocumentBase(std::vector<std::string> input_docs)
{
    // Полная замена базы: очищаем индекс и подменяем хранилище документов
    {
        std::lock_guard<std::mutex> lg(freq_dict_mutex);
        freq_dictionary.clear();
        docs = std::move(input_docs);
    }

    // Индексация в отдельных потоках (по заданию): каждый документ в своём потоке
    std::vector<std::thread> workers;
    workers.reserve(docs.size());

    for (size_t i = 0; i < docs.size(); ++i)
    {
        workers.emplace_back([this, i]()
            {
                indexDocument(i, docs[i]);
            });
    }

    // ожидаем завершения индексации всех документов
    for (auto& th : workers) th.join();

    // гарантируем сортировку по doc_id в freq_dictionary (важно для тестов и детерминизма)
    {
        std::lock_guard<std::mutex> lg(freq_dict_mutex);
        for (auto& [word, vec] : freq_dictionary)
        {
            std::sort(vec.begin(), vec.end(),
                [](const Entry& a, const Entry& b) { return a.doc_id < b.doc_id; });
        }
    }
}

// индексация одного документа: подсчёт числа вхождений каждого слова и слияние в общий словарь
void InvertedIndex::indexDocument(size_t doc_id, const std::string& content)
{
    // подсчёт уникальных слов в документе (локальный счётчик, потокобезопасно)
    std::unordered_map<std::string, size_t> local_counts;
    local_counts.reserve(256);

    auto words = splitWords(content);
    for (const auto& w : words)
    {
        ++local_counts[w];
    }

    // Слияние в общий freq_dictionary под мьютексом
    std::lock_guard<std::mutex> lg(freq_dict_mutex);
    for (const auto& kv : local_counts)
    {
        const std::string& word = kv.first;
        size_t count = kv.second;
        auto& vec = freq_dictionary[word];

        // Вставляем одну запись на документ
        vec.push_back(Entry{ doc_id, count });
    }
}

//  получить список (doc_id, count) для данного слова по всей базе
std::vector<Entry> InvertedIndex::GetWordCount(const std::string& word)
{
    std::lock_guard<std::mutex> lg(freq_dict_mutex);
    auto it = freq_dictionary.find(word);
    if (it == freq_dictionary.end()) return {};
    return it->second; // уже отсортировано по doc_id
}
