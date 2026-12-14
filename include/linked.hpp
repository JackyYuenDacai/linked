#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace linked {
using Bytecode = std::vector<std::uint8_t>;
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Value {
    std::string type = "int";
    double number = 0;
    std::string text;
    std::vector<Value> items;
    std::map<std::string, Value> fields;

    static Value integer(int);
    static Value real(double);
    static Value string(std::string);
    std::string str() const;
};
using Native = std::function<Value(const std::vector<Value> &)>;
struct Options {
    std::vector<std::string> args;
    std::map<std::string, Native> natives;
    std::uint64_t steps = 1000000;
    unsigned threads = 4;
    std::size_t output_limit = 1024 * 1024;
};
struct Result {
    std::string output;
    std::map<std::string, Value> globals;
};
Bytecode compile(const std::string &source);
Result execute(const Bytecode &binary, const Options &options = {});
} // namespace linked
