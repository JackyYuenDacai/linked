#pragma once
#include "code.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace linked::detail {
inline bool numeric(const Value &v) {
    return v.type == "int" || v.type == "bool" || v.type == "float" || v.type == "byte";
}
inline double number(const Value &v, unsigned line) {
    if (!numeric(v) || !std::isfinite(v.number))
        fail(line, "expected finite number, got " + v.type);
    return v.number;
}
inline int checked(double d, unsigned line) {
    if (!std::isfinite(d) || d < INT32_MIN || d > INT32_MAX)
        fail(line, "integer overflow");
    return int(d);
}
inline Value boolean(bool b) {
    auto v = Value::integer(b);
    v.type = "bool";
    return v;
}
inline Value result(double d, bool real, unsigned line) {
    if (!std::isfinite(d))
        fail(line, "non-finite result");
    return real ? Value::real(d) : Value::integer(checked(d, line));
}
inline Value parseNumber(const std::string &s, bool real, unsigned line) {
    size_t used = 0;
    double d;
    try {
        bool hex = s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
        d = real ? std::stod(s, &used) : double(std::stoll(s, &used, hex ? 16 : 10));
    } catch (const std::exception &) {
        fail(line, "invalid number");
    }
    if (!used || used != s.size())
        fail(line, "invalid number");
    return result(d, real, line);
}
inline bool equal(const Value &x, const Value &y) {
    if (numeric(x) && numeric(y))
        return x.number == y.number;
    if (x.type != y.type || x.text != y.text || x.items.size() != y.items.size() ||
        x.fields.size() != y.fields.size())
        return false;
    for (auto &[k, v] : x.fields)
        if (!y.fields.count(k) || !equal(v, y.fields.at(k)))
            return false;
    return std::equal(x.items.begin(), x.items.end(), y.items.begin(), equal);
}
inline Value calculate(Op op, const Value &a, const Value &b, unsigned line) {
    if (op == Op::Eq || op == Op::Ne)
        return boolean(equal(a, b) == (op == Op::Eq));
    if (op == Op::Add && a.type == "string" && b.type == "string") {
        if (a.text.size() + b.text.size() > max_bytes)
            fail(line, "string too long");
        return Value::string(a.text + b.text);
    }
    if (a.type == "matrix" || b.type == "matrix") {
        const bool left = a.type == "matrix", right = b.type == "matrix";
        if (left && right && a.items.size() != b.items.size())
            fail(line, "matrix sizes differ");
        Value out;
        out.type = "matrix";
        for (size_t i = 0; i < (left ? a : b).items.size(); ++i)
            out.items.push_back(calculate(op, left ? a.items[i] : a, right ? b.items[i] : b, line));
        return out;
    }
    double x = number(a, line), y = number(b, line);
    bool real = a.type == "float" || b.type == "float";
    switch (op) {
    case Op::Add:
        return result(x + y, real, line);
    case Op::Sub:
        return result(x - y, real, line);
    case Op::Mul:
        return result(x * y, real, line);
    case Op::Div:
    case Op::Mod:
        if (!y)
            fail(line, "division by zero");
        return result(op == Op::Div ? x / y : std::fmod(x, y), real, line);
    case Op::Pow:
        return result(std::pow(x, y), real || y < 0, line);
    case Op::Lt:
        return boolean(x < y);
    case Op::Le:
        return boolean(x <= y);
    case Op::Gt:
        return boolean(x > y);
    case Op::Ge:
        return boolean(x >= y);
    default:
        fail(line, "unsupported operation");
    }
}
} // namespace linked::detail
