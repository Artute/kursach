#pragma once

#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include "../../json.hpp"

namespace TaskVariant {

    struct Input {
        long double price;
        long double years;
        long double expenses;
        long double repair;
        long double hours;
        bool invalid_json = false;
    };

    struct Output {
        long double annual;
        long double hourly;
        long double payback;
    };

    inline std::string validate(const Input& in) {
        if (in.invalid_json)
            return "Ожидаются пять числовых параметров";
        if (!(in.price >= 0.01L && in.price <= 1e12L))
            return "Цена вне диапазона 0.01–1000000000000";
        if (!(in.years >= 1 && in.years <= 100))
            return "Срок службы вне диапазона 1–100";
        if (!(in.expenses >= 0 && in.expenses <= 1e12L))
            return "Расходы вне диапазона 0–1000000000000";
        if (!(in.repair >= 0 && in.repair <= 1e12L))
            return "Ремонт вне диапазона 0–1000000000000";
        if (!(in.hours >= 1 && in.hours <= 8760))
            return "Часы работы вне диапазона 1–8760";
        return "";
    }

    inline Output calculate(const Input& in) {
        long double depreciation = in.price / in.years;
        // Ремонт и эксплуатация заданы за один год.
        Output out{};
        out.annual = depreciation + in.expenses + in.repair;
        out.hourly = out.annual / in.hours;
        out.payback = in.price / out.annual;
        return out;
    }

    // Читаем одно число целиком, без кавычек и лишних символов.
    inline bool read_number(const std::string& s, long double& value) {
        if (s.empty()) return false;
        size_t first = (s[0] == '-') ? 1 : 0;
        if (s[first] < '0' || s[first] > '9') return false;
        if (s[first] == '0' && s[first + 1] >= '0' && s[first + 1] <= '9')
            return false;
        size_t dot = s.find('.');
        if (dot != std::string::npos && (s[dot + 1] < '0' || s[dot + 1] > '9'))
            return false;
        const char* end = s.data() + s.size();
        auto result = std::from_chars(s.data(), end, value);
        return result.ec == std::errc() && result.ptr == end && std::isfinite(value);
    }

    inline Input parse(const std::string& body) {
        const std::string keys[] = {
            "первоначальная_стоимость", "срок_службы",
            "годовые_эксплуатационные_расходы", "затраты_на_ремонт",
            "часов_работы_в_год"
        };
        long double values[5]{};
        bool seen[5]{};
        Input error{};
        error.invalid_json = true;

        // Принимаем объект с ключами или массив в порядке из задания.
        if (body.find_first_of("\v\f") != std::string::npos) return error;
        std::istringstream stream(body);
        const std::string digits = "0123456789+-.eE";
        char ch;
        if (!(stream >> ch) || (ch != '{' && ch != '[')) return error;
        bool object = (ch == '{');
        for (int i = 0; i < 5; ++i) {
            if (i > 0 && (!(stream >> ch) || ch != ',')) return error;
            int k = i;
            if (object) {
                std::string key;
                if (!(stream >> ch) || ch != '"') return error;
                std::getline(stream, key, '"');
                if (!(stream >> ch) || ch != ':') return error;
                k = 0;
                while (k < 5 && keys[k] != key) ++k;
                if (k == 5 || seen[k]) return error;
                seen[k] = true;
            }

            stream >> std::ws;
            std::string number;
            while (stream.get(ch)) {
                if (digits.find(ch) == std::string::npos) {
                    stream.unget();
                    break;
                }
                number += ch;
            }
            if (!read_number(number, values[k])) return error;
        }
        if (!(stream >> ch) || ch != (object ? '}' : ']')) return error;
        if (stream >> ch) return error;
        return {values[0], values[1], values[2], values[3], values[4]};
    }

    inline std::string fixed_two(long double value) {
        std::ostringstream text;
        text << std::fixed << std::setprecision(2) << value;
        return text.str();
    }

    inline std::string to_json(const Output& out) {
        // Краткая десятичная запись годовой суммы без лишних нулей.
        char buffer[64];
        auto end = std::to_chars(buffer, buffer + sizeof(buffer),
                                 static_cast<double>(out.annual),
                                 std::chars_format::fixed);
        std::string annual(buffer, end.ptr);
        JObj o;
        o.str("годовая_стоимость_владения",
              "Годовая стоимость владения: " + annual);
        o.str("себестоимость_часа",
              "Себестоимость часа работы: " + fixed_two(out.hourly));
        o.str("срок_окупаемости",
              "Срок окупаемости: " + fixed_two(out.payback) + " лет");
        return o.str();
    }

} // namespace TaskVariant
