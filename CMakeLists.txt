cmake_minimum_required(VERSION 3.14)
project(Kursach73 VERSION 1.0 LANGUAGES CXX)

# ----------------------------------------------------------------------------
# Стандарт C++17 (нужен для inline-переменных и structured bindings)
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Собираем все .cpp и .hpp файлы проекта
# ----------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES "main.cpp" "src/**/*.hpp" "src/**/*.cpp")
add_executable(rest_server ${SOURCES})

# ----------------------------------------------------------------------------
# Многопоточность (используется httplib.h)
# ----------------------------------------------------------------------------
find_package(Threads REQUIRED)
target_link_libraries(rest_server PRIVATE Threads::Threads)

# ----------------------------------------------------------------------------
# Платформенные зависимости
# ----------------------------------------------------------------------------
if(WIN32)
    # Windows: сокеты линкуются отдельно
    target_link_libraries(rest_server PRIVATE ws2_32)
else()
    # Linux / macOS: системная SQLite
    find_package(SQLite3 REQUIRED)
    if(TARGET SQLite3::SQLite3)
        target_link_libraries(rest_server PRIVATE SQLite3::SQLite3)
    else()
        target_link_libraries(rest_server PRIVATE SQLite::SQLite3)
    endif()
endif()

enable_testing()
add_executable(variant_tests tests/test_main.cpp)
target_include_directories(variant_tests PRIVATE src/modules/individual)
add_test(NAME variant73 COMMAND variant_tests)
if(MSVC)
    target_compile_options(rest_server PRIVATE /utf-8)
    target_compile_options(variant_tests PRIVATE /utf-8)
endif()

# HTTP regression client, run against a started local server.
add_executable(http_tests tests/http_test.cpp)
target_link_libraries(http_tests PRIVATE Threads::Threads)
if(WIN32)
    target_link_libraries(http_tests PRIVATE ws2_32)
endif()
if(MSVC)
    target_compile_options(http_tests PRIVATE /utf-8)
endif()
