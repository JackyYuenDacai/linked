#include "code.hpp"
#include <algorithm>
namespace linked::detail {
namespace {
constexpr char magic[] = "LNK\1";

void put(Bytecode &b, uint32_t n) {
    for (int j = 0; j < 4; ++j) {
        b.push_back(uint8_t(n));
        n >>= 8;
    }
}
void emit(Bytecode &b, const Code &c, unsigned depth) {
    if (depth > max_depth)
        fail(c.line, "expression too deep");
    b.push_back(uint8_t(c.op));
    put(b, c.line);
    for (auto s : {&c.name, &c.type}) {
        put(b, uint32_t(s->size()));
        b.insert(b.end(), s->begin(), s->end());
    }
    put(b, uint32_t(c.args.size()));
    if (b.size() > max_bytes)
        fail(c.line, "bytecode exceeds 4 MiB");
    for (auto &arg : c.args)
        emit(b, arg, depth + 1);
}
struct Reader {
    const Bytecode &b;
    size_t pos = 4;
    uint32_t word() {
        if (b.size() - pos < 4)
            throw Error("truncated bytecode");
        uint32_t n = 0;
        for (int j = 0; j < 4; j++)
            n |= uint32_t(b[pos++]) << (8 * j);
        return n;
    }
    std::string string() {
        auto n = word();
        if (n > b.size() - pos)
            throw Error("bad operand length");
        pos += n;
        return std::string((const char *)b.data() + pos - n, n);
    }
    Code read(unsigned depth) {
        if (depth > max_depth || pos == b.size())
            throw Error("invalid bytecode tree");
        auto op = Op(b[pos++]);
        if (op > Op::Or)
            throw Error("unknown opcode");
        Code c(op, word());
        c.name = string();
        c.type = string();
        auto n = word();
        uint32_t min = 0, max = 0;
        switch (op) {
        case Op::Block:
        case Op::Matrix:
        case Op::Struct:
        case Op::Call:
        case Op::External:
            max = UINT32_MAX;
            break;
        case Op::Func:
            min = 1;
            max = UINT32_MAX;
            break;
        case Op::Var:
        case Op::Shared:
        case Op::Return:
            max = 1;
            break;
        case Op::If:
            min = 2;
            max = 3;
            break;
        case Op::For:
            min = max = 4;
            break;
        case Op::Parallel:
        case Op::Field:
        case Op::Pre:
        case Op::Post:
        case Op::Neg:
        case Op::Pos:
        case Op::Not:
            min = max = 1;
            break;
        case Op::Integer:
        case Op::Real:
        case Op::Text:
        case Op::Boolean:
        case Op::Load:
            break;
        default:
            min = max = 2;
        }
        if (n < min || n > max || n > (b.size() - pos) / 17)
            throw Error("invalid operand count");
        for (uint32_t j = 0; j < n; ++j)
            c.add(read(depth + 1));
        if ((op == Op::Func || op == Op::Parallel) && c.args.back().op != Op::Block)
            throw Error("expected block");
        if (op == Op::Func || op == Op::Struct || op == Op::External) {
            for (size_t j = 0; j < c.args.size() - (op == Op::Func); ++j)
                if (c.args[j].op != Op::Var || !c.args[j].args.empty())
                    throw Error("invalid field or parameter");
        }
        return c;
    }
};
} // namespace
Bytecode encode(const Code &c) {
    Bytecode b(magic, magic + 4);
    emit(b, c, 0);
    return b;
}
Code decode(const Bytecode &b) {
    if (b.size() < 4 || b.size() > max_bytes || !std::equal(magic, magic + 4, b.begin()))
        throw Error("bad Linked bytecode or version");
    Reader r{b};
    Code c = r.read(0);
    if (c.op != Op::Block || r.pos != b.size())
        throw Error("invalid program");
    return c;
}
} // namespace linked::detail
