# Курсовой проект №73
## Калькулятор стоимости владения оборудованием

## Исходный код

> [Код расчёта стоимости](src/modules/individual/variant_mine.hpp) · [Код запуска программы](main.cpp)

```cpp
inline Output calculate(const Input& in) {
    const double expenses = in.running + in.repairs;
    const double lifecycle = in.price + in.lifetime * expenses;
    const double annual = in.price / in.lifetime + expenses;
    const double cash_flow = in.income.value_or(0) - expenses;
    Output output{annual, annual / in.hours, lifecycle, std::nullopt, in.income.has_value()};
    if (cash_flow > 0) output.payback = in.price / cash_flow;
    return output;
}
```

Учебное веб-приложение на C++17, cpp-httplib и SQLite. Введите цену оборудования, срок службы, годовые расходы и часы работы. Калькулятор определит стоимость владения за год и за весь срок службы, а также себестоимость часа. Срок окупаемости рассчитывается по годовому доходу или экономии. Результаты сохраняются в личной истории.

## Сборка и запуск

Нужны компилятор C++17, CMake 3.14+ и SQLite. На Linux установите пакет разработки SQLite, на macOS используется библиотека из SDK. На Windows нужны SQLite DLL и C++17-компилятор.

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    ./build/rest_server

Запускайте из корня проекта. На Windows используйте соответствующий путь к сборке, например build\Release\rest_server.exe. Откройте http://127.0.0.1:8080. Другой порт можно передать первым аргументом. Учебные логины user1, admin1 и owner1 используют пароль, совпадающий с логином. Сервер слушает адрес 127.0.0.1, учебная база создаётся в data/rest.db.

Сборка без CMake на macOS:

    mkdir -p build
    c++ -std=c++17 -pthread main.cpp -lsqlite3 -o build/rest_server
    c++ -std=c++17 -Isrc/modules/individual tests/test_main.cpp -o build/variant_tests
    c++ -std=c++17 -pthread tests/http_test.cpp -o build/http_tests
    ./build/variant_tests

## API

Основной интерфейс находится на /, техническая консоль на /api.html:

| Метод и путь | Назначение |
|---|---|
| POST /api/v1.1/auth/login | Получить Bearer-токен |
| POST /api/v1.1/works/calc-individual | Рассчитать показатели и сохранить результат |
| GET /api/v1.1/works/history-individual?limit=10 | Получить собственные расчёты |
| GET /api/v1.1/admin/run-tests-individual | Выполнить модульные тесты, требуется роль admin или owner |

Пример тела расчёта:

    {"price":100000,"lifetime":5,"running":10000,"repairs":5000,"hours":2000,"income":50000}

В этом примере стоимость владения за год составляет 35 000 руб., за весь срок службы — 175 000 руб., себестоимость часа — 17,50 руб./ч, срок окупаемости — 2,86 года. Поле `income` можно опустить.
