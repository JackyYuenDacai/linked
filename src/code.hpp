#pragma once
#include "linked.hpp"
namespace linked::detail {
enum class Op : uint8_t {
    Block,
    Var,
    Shared,
    Struct,
    Func,
    External,
    Return,
    If,
    While,
    For,
    Parallel,
    Integer,
    Real,
    Text,
    Boolean,
    Matrix,
    Load,
    Call,
    Field,
    Index,
    Assign,
    Pre,
    Post,
    Neg,
    Pos,
    Not,
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Pow,
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
    And,
    Or
};
struct Code {
    Op op;
    unsigned line;
    std::string name, type;
    std::vector<Code> args;
    Code(Op op, unsigned line, std::string name = {}, std::string type = {})
        : op(op), line(line), name(std::move(name)), type(std::move(type)) {}
    void add(Code c) { args.push_back(std::move(c)); }
};
[[noreturn]] inline void fail(unsigned line, const std::string &what) {
    throw Error("line " + std::to_string(line) + ": " + what);
}
constexpr size_t max_bytes = 4 * 1024 * 1024;
constexpr unsigned max_depth = 96;
Bytecode encode(const Code &);
Code decode(const Bytecode &);
} // namespace linked::detail
