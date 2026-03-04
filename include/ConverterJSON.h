#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <utility>  // std::pair

// класс для работы с файлами JSON
class ConverterJSON
{
public:
    // конструктор по умолчанию
    ConverterJSON() = default;

    // получить тексты документов по путям из config.json
    std::vector<std::string> GetTextDocuments();

    // прочитать max_responses, по умолчанию 5
    int GetResponsesLimit();

    // прочитать запросы из requests.json
    std::vector<std::string> GetRequests();

    // записать ответы в answers.json
    void putAnswers(const std::vector<std::vector<std::pair<int, float>>>& answers);

private:

    // вспомогательные методы
    void ensureConfigLoaded();
    void ensureRequestsLoaded();

    // кэш загруженного состояния
    bool config_loaded_ = false; // флаг успешной однократной загрузки config.json
    bool requests_loaded_ = false; // флаг успешной однократной загрузки requests.json

    // параметры из config.json и requests.json
    std::string engine_name_; // имя движка из config.json::config.name
    std::string engine_version_; // версия движка из config.json::config.version
    int max_responses_ = 5; // лимит ответов на запрос (по умолчанию 5)
    std::vector<std::string> file_paths_; // абсолютные пути к документам (из "files", нормализованы)
    std::vector<std::string> requests_; // запросы из requests.json (может быть пустым)

    // валидация версии
    void validateVersion(const std::string& version_in_cfg);

    // сообщения об ошибках по ТЗ
    [[noreturn]] void throwConfigMissing(); // генерирует исключение при отсутствии config.json
    [[noreturn]] void throwConfigEmpty(); // генерирует исключение при пустом (некорректном) config.json
};






