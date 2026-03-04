#pragma once
#include <map>
#include <mutex>
#include <string>
#include <vector>

// структура Entry
struct Entry
{
    size_t doc_id; // идентификатор документа (позиция в массиве docs)
    size_t count; // количество вхождений слова в этом документе
    // Равенство по doc_id и count.
    bool operator==(const Entry& other) const
    {
        return (doc_id == other.doc_id && count == other.count);
    }
};

// Класс инвертированного индекса
class InvertedIndex
{
public:
    // конструктор по умолчанию: создаёт пустую базу документов и пустой индекс
    InvertedIndex() = default;

    // полная переиндексация базы документов
    void UpdateDocumentBase(std::vector<std::string> input_docs);

    // частота слова по базе
    std::vector<Entry> GetWordCount(const std::string& word);

private:
    std::vector<std::string> docs;  // содержимое документов
    std::map<std::string, std::vector<Entry>> freq_dictionary;  // частотный словарь
    std::mutex freq_dict_mutex; // мьютекс для синхронизации доступа при построении словаря.

    // индексирует один документ: извлекает слова и обновляет частоты в freq_dictionary
    void indexDocument(size_t doc_id, const std::string& content);
};
