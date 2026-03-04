#include "ConverterJSON.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>
#include <iomanip>   // std::setw, std::setfill

using nlohmann::json;

namespace
{
    namespace fs = std::filesystem;

    // Поиск файла среди кандидатов, поднимаясь вверх от текущего рабочего каталога.
    // Возвращает путь к найденному файлу или пустой path().
    fs::path findFileUpwards(std::initializer_list<const char*> candidates, int max_levels = 10)
    {
        fs::path dir = fs::current_path(); // стартовая директория
        for (int level = 0; level <= max_levels; ++level) // для каждого уровня (до max_levels) 
        {
            for (const char* rel : candidates) // проверяем всех кандидатов в текущей директории
            {
                fs::path p = dir / rel;
                std::error_code ec;
                if (fs::exists(p, ec) && fs::is_regular_file(p, ec)) // если найден обычный файл — возвращаем полный путь 
                {
                    return p; // возвращаем полный путь
                }
            }
            if (!dir.has_parent_path() || dir == dir.parent_path()) break;
            dir = dir.parent_path();
        }
        return {};
    }
}

// проверка версии движка из config.json
void ConverterJSON::validateVersion(const std::string& version_in_cfg)
{
    // если версия не 0.1
    if (version_in_cfg != "0.1")
        throw std::runtime_error("config.json has incorrect file version"); // бросаем исключение
    (void)version_in_cfg; // подавление предупреждения об неиспользуемой переменной (на случай отключения проверки)
}

// исключение при отсутствии config.json.
[[noreturn]] void ConverterJSON::throwConfigMissing()
{
    throw std::runtime_error("config file is missing"); // cообщение соответствует требованиям ТЗ
}

// исключение при пустом/битом/некорректном config.json
[[noreturn]] void ConverterJSON::throwConfigEmpty()
{
    throw std::runtime_error("config file is empty"); // cообщение соответствует требованиям ТЗ
}

void ConverterJSON::ensureConfigLoaded()
{
    if (config_loaded_) return;
    // ищем config.json вверх от рабочего каталога (актуально для запуска из out/build/.../src)
    const auto cfg_path = findFileUpwards({ "config.json" });
    if (cfg_path.empty())
    {
        throwConfigMissing(); // сообщение должно соответствовать ТЗ
    }
    std::ifstream ifs(cfg_path);
    if (!ifs)
    {
        throwConfigMissing();  // файл найден, но не открылся — трактуем как «отсутствует» согласно ТЗ
    }
    json j;
    try
    {
        ifs >> j;
    }
    catch (...)
    {
        throwConfigEmpty(); // синтаксическая ошибка/пустой ввод и т.п.
    }

    // базовая структура: секция "config" должна присутствовать
    if (!j.contains("config") || j["config"].is_null())
    {
        throwConfigEmpty();
    }

    const auto& jc = j["config"];

    // обязательные поля: name, version
    if (!jc.contains("name") || !jc.contains("version"))
    {
        throwConfigEmpty();
    }

    // читаем имя/версию и валидируем версию
    engine_name_ = jc.value("name", "");
    engine_version_ = jc.value("version", "");
    validateVersion(engine_version_);

    // max_responses 
    if (jc.contains("max_responses") && jc["max_responses"].is_number_integer())
    {
        max_responses_ = jc["max_responses"].get<int>(); // берём целое значение
        if (max_responses_ <= 0) // валидируем на > 0
            max_responses_ = 5;
    }
    else
    {
        max_responses_ = 5; // иначе по умолчанию 5
    }

    // делаем пути к файлам абсолютными относительно директории config.json
    file_paths_.clear();
    const std::filesystem::path cfg_dir = cfg_path.parent_path();
    if (j.contains("files") && j["files"].is_array())
    {
        for (const auto& item : j["files"])
        {
            if (item.is_string())
            {
                std::filesystem::path p = item.get<std::string>();

                // относительные пути считаем относительно каталога config.json
                if (p.is_relative()) p = cfg_dir / p;

                // weakly_canonical: пытаемся нормализовать; при ошибке оставляем как есть
                std::error_code ec;
                std::filesystem::path normalized = std::filesystem::weakly_canonical(p, ec);
                file_paths_.push_back((ec ? p : normalized).string());
            }
        }
    }

    // небольшой информативный вывод
    std::cout << "Starting " << engine_name_ << std::endl;
    config_loaded_ = true;
}

void ConverterJSON::ensureRequestsLoaded()
{
    if (requests_loaded_) return;

    // ищем requests.json вверх от рабочего каталога (обычно в корне проекта)
    const auto req_path = findFileUpwards({ "requests.json" });
    if (req_path.empty())
    {
        // по ТЗ отсутствие requests.json — не ошибка: просто пустые запросы
        requests_.clear();
        requests_loaded_ = true;
        return;
    }
    std::ifstream ifs(req_path);
    if (!ifs)
    {
        requests_.clear();
        requests_loaded_ = true;
        return;
    }
    json j;
    try
    {
        ifs >> j;
    }
    catch (...)
    {
        // некорректный JSON — трактуем как отсутствие запросов
        requests_.clear();
        requests_loaded_ = true;
        return;
    }
    requests_.clear();
    if (j.contains("requests") && j["requests"].is_array())
    {
        for (const auto& item : j["requests"])
        {
            if (item.is_string())
            {
                requests_.push_back(item.get<std::string>());
            }
        }
    }
    // жёсткое ограничение на число запросов
    if (requests_.size() > 1000) requests_.resize(1000);
    requests_loaded_ = true;
}

// возвращает содержимое текстовых документов, перечисленных в config.json
std::vector<std::string> ConverterJSON::GetTextDocuments()
{
    ensureConfigLoaded();
    std::vector<std::string> docs;
    docs.reserve(file_paths_.size());

    for (const auto& abs : file_paths_)
    {
        std::ifstream ifs(abs);
        if (!ifs)
        {
            std::cerr << "File not found: " << abs << std::endl;
            docs.emplace_back("");
            continue;
        }
        std::ostringstream oss;
        oss << ifs.rdbuf();
        docs.push_back(oss.str());
    }
    return docs;
}

// возвращает лимит релевантных ответов на запрос (из config.json или 5 по умолчанию)
int ConverterJSON::GetResponsesLimit()
{
    ensureConfigLoaded();
    return max_responses_;
}

// возвращает список поисковых запросов из requests.json (или пустой список)
std::vector<std::string> ConverterJSON::GetRequests()
{
    ensureRequestsLoaded();
    return requests_;
}

// записывает ответы на запросы в answers.json рядом с config.json и requests.json
void ConverterJSON::putAnswers(const std::vector<std::vector<std::pair<int, float>>>& answers)
{
    namespace fs = std::filesystem;

    // пишем answers.json рядом с config.json (в корне проекта)
    fs::path outPath;
    if (auto cfg = findFileUpwards({ "config.json" }); !cfg.empty())
    {
        outPath = cfg.parent_path() / "answers.json";
    }
    else
    {
        // фолбэк — рабочая директория
        outPath = fs::current_path() / "answers.json";
    }
    std::ofstream ofs(outPath, std::ios::trunc);
    if (!ofs)
    {
        throw std::runtime_error(std::string("cannot open for writing: ") + outPath.string());
    }
    json root;
    json janswers = json::object();
    for (size_t i = 0; i < answers.size(); ++i)
    {
        // requestXYZ с ведущими нулями (ширина 3)
        std::ostringstream req_id;
        req_id << "request" << std::setfill('0') << std::setw(3) << (i + 1);

        json jreq;
        if (answers[i].empty())
        {
            jreq["result"] = "false";
        }
        else
        {
            jreq["result"] = "true";
            json rel = json::array();
            for (const auto& [docid, rank_f] : answers[i])
            {
                json item;
                item["docid"] = docid;
                item["rank"] = rank_f; // без округления — точное значение
                rel.push_back(std::move(item));
            }
            jreq["relevance"] = std::move(rel);
        }
        janswers[req_id.str()] = std::move(jreq);
    }
    root["answers"] = std::move(janswers);

    // вывод с отступами в 4 пробела
    ofs << root.dump(4) << std::endl;
    std::cout << "answers.json written to: " << outPath.string() << std::endl;
}


