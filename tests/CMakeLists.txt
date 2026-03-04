include(FetchContent)
# Подтягиваем GoogleTest из GitHub (закреплённый релиз для воспроизводимости)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# Для MSVC: согласуем CRT с родительским проектом
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
# Исполняемый файл с тестами
add_executable(search_engine_tests
    test.cpp
    TestCaseInvertedIndex.cpp
    TestCaseSearchServer.cpp
)
# Линкуемся с библиотекой проекта и GTest
target_link_libraries(search_engine_tests
    PRIVATE
        search_engine_lib
        gtest_main           
)
# Для запуска в VS/IDE: чтобы тесты видели config.json в корне проекта
set_property(TARGET search_engine_tests PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
# Регистрируем тесты в CTest, чтобы IDE их “увидела”
include(GoogleTest)
gtest_discover_tests(search_engine_tests
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    DISCOVERY_TIMEOUT 60
)
