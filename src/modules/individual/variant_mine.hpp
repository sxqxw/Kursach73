#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <regex>
#include <sstream>
#include <string>
#include <optional>

#include "../../json.hpp"

namespace TaskVariant {
struct Input {
    double price = 0, lifetime = 0, running = 0, repairs = 0, hours = 0;
    std::string parse_error;
    std::optional<double> income;
};

struct Output {
    double annual, hourly, lifecycle;
    std::optional<double> payback;
    bool income_provided;
};

inline const std::array<std::string, 6> keys = {
    "price", "lifetime", "running", "repairs", "hours", "income"};

inline Input parse(const std::string& body) {
    Input in;
    const std::regex object(R"(^[ \t\r\n]*\{([\s\S]*)\}[ \t\r\n]*$)");
    const std::regex field(R"rx(^[ \t\r\n]*"([a-z_]+)"[ \t\r\n]*:[ \t\r\n]*(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)[ \t\r\n]*(,|$))rx");
    std::smatch m;
    if (body.size() > 4096 || !std::regex_match(body,m,object)) {
        in.parse_error = "Expected a JSON object (max 4096 bytes)";
        return in;
    }
    std::string rest = m[1];
    double income = 0;
    std::array<double*, 6> dest = {
        &in.price, &in.lifetime, &in.running, &in.repairs, &in.hours, &income};
    std::array<bool, 6> seen{};
    while (rest.find_first_not_of(" \t\r\n") != std::string::npos) {
        if (!std::regex_search(rest,m,field)) {
            in.parse_error = "Invalid numeric JSON field"; return in;
        }
        auto it = std::find(keys.begin(),keys.end(),m[1].str());
        if (it == keys.end()) { in.parse_error = "Unknown field"; return in; }
        size_t i = static_cast<size_t>(it-keys.begin());
        if (seen[i]) { in.parse_error = "Duplicate field: " + keys[i]; return in; }
        std::istringstream number(m[2].str()); number.imbue(std::locale::classic());
        if (!(number >> *dest[i]) || !std::isfinite(*dest[i])) {
            in.parse_error = "Invalid number: " + keys[i]; return in;
        }
        seen[i] = true;
        bool comma = m[3] == ",";
        rest = m.suffix().str();
        if (comma && rest.find_first_not_of(" \t\r\n") == std::string::npos) {
            in.parse_error = "Trailing comma"; return in;
        }
    }
    for (size_t i=0;i<seen.size()-1;++i) if (!seen[i]) {
        in.parse_error = "Missing field: " + keys[i]; break;
    }
    if (seen.back()) in.income = income;
    return in;
}
inline std::string validate(const Input& in) {
    if (!in.parse_error.empty()) return in.parse_error;
    const std::array<double, 6> values = {
        in.price, in.lifetime, in.running, in.repairs, in.hours, in.income.value_or(0)};
    constexpr std::array<double, 6> minimum = {0.01, 1, 0, 0, 1, 0};
    constexpr std::array<double, 6> maximum = {1e12, 100, 1e12, 1e12, 8760, 1e12};
    for (size_t i = 0; i < values.size(); ++i) {
        if (!std::isfinite(values[i]) || values[i] < minimum[i] || values[i] > maximum[i])
            return "Значение вне допустимого диапазона: " + keys[i];
    }
    return "";
}

inline Output calculate(const Input& in) {
    const double expenses = in.running + in.repairs;
    const double lifecycle = in.price + in.lifetime * expenses;
    const double annual = in.price / in.lifetime + expenses;
    const double cash_flow = in.income.value_or(0) - expenses;
    Output output{annual, annual / in.hours, lifecycle, std::nullopt, in.income.has_value()};
    if (cash_flow > 0) output.payback = in.price / cash_flow;
    return output;
}

inline std::string fixed(double value, int precision) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

inline std::string to_json(const Output& out) {
    JArr result;
    const auto add = [&result](const std::string& value) {
        result.add("\"" + jesc(value) + "\"");
    };
    add("Годовая стоимость владения: " + fixed(out.annual, 2) + " руб.");
    add("Себестоимость часа работы: " + fixed(out.hourly, 2) + " руб./ч");
    if (out.payback) {
        add("Срок окупаемости: " + fixed(*out.payback, 2) + " лет");
    } else if (out.income_provided) {
        add("Срок окупаемости: отсутствует при заданном денежном потоке");
    } else {
        add("Срок окупаемости: укажите годовой доход или экономию");
    }
    add("Стоимость владения за весь срок службы: " + fixed(out.lifecycle, 2) + " руб.");
    return result.str();
}
}
