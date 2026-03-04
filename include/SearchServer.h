#pragma once
#include "InvertedIndex.h"
#include <string>
#include <vector>
#include <cmath>

struct RelativeIndex
{
    size_t doc_id; // идентификатор документа (индекс в InvertedIndex)
    float rank; // нормализованная релевантность от 0 до 1

    // сравнение с учётом погрешности вычислений с плавающей запятой.
    bool operator==(const RelativeIndex& other) const
    {
        return (doc_id == other.doc_id && std::abs(rank - other.rank) < 1e-6f);
    }
};

// поисковый сервер: формирует ранжированные списки документов для набора запросов
class SearchServer
{
public:
    // cоздаёт сервер поверх уже построенного инвертированного индекса.
    explicit SearchServer(InvertedIndex& idx, size_t max_responses = 5) : _index(idx), max_responses_(max_responses ? max_responses : 5) {}

    // настроить/получить лимит top-N
    void setMaxResponses(size_t n)
    {
        max_responses_ = n ? n : 5;
    }
    size_t getMaxResponses() const
    {
        return max_responses_;
    }

    // вернёт список релевантностей для каждого запроса
    // ограничение top-N: по умолчанию 5 (соответствует ТЗ и тестам)
    std::vector<std::vector<RelativeIndex>> search(const std::vector<std::string>& queries_input);

private:
    InvertedIndex& _index; // ссылка на инвертированный индекс
    size_t max_responses_ = 5; // лимит top-N (по умолчанию 5, либо из config.json через main)
};
