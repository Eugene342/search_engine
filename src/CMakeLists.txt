# Библиотека логики
add_library(search_engine_lib
    ConverterJSON.cpp
    InvertedIndex.cpp
    SearchServer.cpp
)

target_include_directories(search_engine_lib
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

# nlohmann_json
target_link_libraries(search_engine_lib
    PRIVATE
        nlohmann_json::nlohmann_json
)

# Передаём в код путь к корню проекта
target_compile_definitions(search_engine_lib
    PUBLIC
        PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}"
)

# Исполняемый файл
add_executable(search_engine
    main.cpp
)

target_link_libraries(search_engine
    PRIVATE
        search_engine_lib
)
