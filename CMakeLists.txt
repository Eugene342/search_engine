# рекомендуется понизить до 3.20 для лучшей совместимости
cmake_minimum_required(VERSION 3.20)

# версия проекта
project(search_engine VERSION 0.1)

# стандарт с++ 20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Общие флаги
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# nlohmann_json через FetchContent
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(nlohmann_json)

# добавить подпапку src
add_subdirectory(src)

# CTest + тесты
include(CTest)            # добавляет опцию BUILD_TESTING и интеграцию с IDE (CTest)
if(BUILD_TESTING)         # можно отключить сборку тестов: -DBUILD_TESTING=OFF
  enable_testing()        # включает CTest в проекте
  add_subdirectory(tests) # сами тесты
endif()
