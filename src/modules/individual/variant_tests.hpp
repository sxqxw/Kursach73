#pragma once
#include "variant_mine.hpp"
#include <vector>

namespace TaskVariant {
struct Case { std::string name; bool ok; };

inline std::vector<Case> run_tests() {
    const auto sample = parse(R"({"price":100000,"lifetime":5,"running":10000,"repairs":5000,"hours":2000,"income":50000})");
    const auto second = parse(R"({"price":500000,"lifetime":10,"running":50000,"repairs":20000,"hours":5000})");
    const auto first_output = calculate(sample);
    const auto second_output = calculate(second);
    const Input minimum{0.01, 1, 0, 0, 1, "", std::nullopt};
    const Input maximum{1e12, 100, 1e12, 1e12, 8760, "", 1e12};
    auto changed = sample;
    changed.income = 15000;
    const auto zero_flow = calculate(changed);
    changed.income = 0;
    const auto negative_flow = calculate(changed);
    changed.hours = 0;
    const auto invalid_hours = validate(changed);
    changed.hours = 2000;
    changed.income = -1;
    return {
        {"six-field input", validate(sample).empty()},
        {"annual and hourly cost", first_output.annual == 35000 && first_output.hourly == 17.5},
        {"lifecycle cost", first_output.lifecycle == 175000},
        {"positive payback", first_output.payback && fixed(*first_output.payback, 2) == "2.86"},
        {"five-field input", validate(second).empty() && !second_output.income_provided},
        {"second sample cost", second_output.annual == 120000 && second_output.hourly == 24 &&
            second_output.lifecycle == 1200000},
        {"inclusive extremes", validate(minimum).empty() && validate(maximum).empty()},
        {"zero and negative cash flow", !zero_flow.payback && !negative_flow.payback &&
            zero_flow.income_provided && negative_flow.income_provided},
        {"invalid hours and income", !invalid_hours.empty() && !validate(changed).empty()},
        {"missing, duplicate and trailing comma", !validate(parse("{}")).empty() &&
            !validate(parse(R"({"price":1,"price":2})")).empty() &&
            !validate(parse(R"({"price":1,})")).empty()},
        {"number syntax", !validate(parse(R"({"price":"100000"})")).empty() &&
            !validate(parse(R"({"price":1e9999})")).empty()},
        {"output formatting", to_json(first_output).find("17.50 руб./ч") != std::string::npos &&
            to_json(second_output).find("укажите годовой доход") != std::string::npos}
    };
}

inline std::string tests_json() {
    int passed = 0, failed = 0;
    JArr details;
    for (const auto& test : run_tests()) {
        test.ok ? ++passed : ++failed;
        JObj item;
        item.str("name", test.name);
        item.raw("ok", test.ok ? "true" : "false");
        details.add(item.str());
    }
    JObj report;
    report.int_("passed", passed);
    report.int_("failed", failed);
    report.raw("tests", details.str());
    return report.str();
}
}
