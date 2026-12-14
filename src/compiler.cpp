#include "code.hpp"
#include <cctype>
#include <set>

namespace linked {
using namespace detail;
namespace {
enum Kind { Id, Number, Quoted, Symbol, End };
struct Token {
    Kind kind;
    std::string s;
    unsigned line;
};
bool digit(char c) {
    return c >= '0' && c <= '9';
}
bool letter(char c) {
    return std::isalpha((unsigned char)c) || c == '_';
}
std::vector<Token> lex(const std::string &s) {
    std::vector<Token> tokens;
    unsigned line = 1;
    size_t i = s.compare(0, 3, "\xef\xbb\xbf") == 0 ? 3 : 0;
    auto peek = [&]() { return i < s.size() ? s[i] : '\0'; };
    while (i < s.size()) {
        if (tokens.size() > 150000)
            fail(line, "too many tokens");
        size_t start = i;
        char c = s[i++];
        if (std::isspace((unsigned char)c)) {
            line += c == '\n';
            continue;
        }
        if (c == '/' && peek() == '/') {
            while (i < s.size() && s[i] != '\n')
                ++i;
            continue;
        }
        if (c == '/' && peek() == '*') {
            ++i;
            while (i + 1 < s.size() && s.compare(i, 2, "*/"))
                line += s[i++] == '\n';
            if (i + 1 >= s.size())
                fail(line, "unclosed comment");
            i += 2;
            continue;
        }
        Kind kind = Symbol;
        if (letter(c)) {
            kind = Id;
            while (letter(peek()) || digit(peek()))
                ++i;
        } else if (digit(c) || (c == '.' && digit(peek()))) {
            kind = Number;
            if (c == '0' && (peek() == 'x' || peek() == 'X')) {
                ++i;
                if (!std::isxdigit((unsigned char)peek()))
                    fail(line, "expected hexadecimal digits");
                while (std::isxdigit((unsigned char)peek()))
                    ++i;
            } else {
                while (digit(peek()))
                    ++i;
                if (c != '.' && peek() == '.') {
                    ++i;
                    while (digit(peek()))
                        ++i;
                }
                if (peek() == 'e' || peek() == 'E') {
                    ++i;
                    if (peek() == '+' || peek() == '-')
                        ++i;
                    if (!digit(peek()))
                        fail(line, "expected exponent");
                    while (digit(peek()))
                        ++i;
                }
            }
        } else if (c == '"') {
            std::string out;
            while (i < s.size() && peek() != '"') {
                char ch = s[i++];
                if (ch == '\n')
                    fail(line, "newline in string");
                if (ch == '\\') {
                    if (i >= s.size())
                        fail(line, "incomplete escape");
                    ch = s[i++];
                    if (ch == 'n')
                        ch = '\n';
                    else if (ch == 't')
                        ch = '\t';
                    else if (ch == 'r')
                        ch = '\r';
                    else if (ch != '"' && ch != '\\')
                        fail(line, "unknown string escape");
                }
                out += ch;
            }
            if (i == s.size())
                fail(line, "unclosed string");
            ++i;
            tokens.push_back({Quoted, std::move(out), line});
            continue;
        } else {
            static const std::set<std::string> pairs = {
                "==", "!=", "<=", ">=", "&&", "||", "++", "--"};
            if (pairs.count(s.substr(start, 2)))
                ++i;
        }
        tokens.push_back({kind, s.substr(start, i - start), line});
    }
    tokens.push_back({End, "<end>", line});
    return tokens;
}
struct Guard {
    unsigned &depth;
    Guard(unsigned &d, unsigned line) : depth(d) {
        if (++depth > max_depth)
            fail(line, "nesting too deep");
    }
    ~Guard() { --depth; }
};
struct Parser {
    std::vector<Token> t;
    size_t pos = 0;
    unsigned depth = 0;
    const Token &token() const { return t[pos]; }
    bool at(const std::string &s) const {
        return token().kind != Quoted && token().kind != End && token().s == s;
    }
    bool eat(const std::string &s) {
        if (!at(s))
            return false;
        ++pos;
        return true;
    }
    void need(const std::string &s) {
        if (!eat(s))
            fail(token().line, "expected '" + s + "', got '" + token().s + "'");
    }
    std::string id() {
        if (token().kind != Id)
            fail(token().line, "expected identifier");
        return t[pos++].s;
    }
    Code block(bool top = false) {
        Code b(Op::Block, token().line);
        if (!top)
            need("{");
        while (token().kind != End && (top || !at("}"))) {
            if (eat(";"))
                continue;
            b.add(statement(top));
        }
        if (!top)
            need("}");
        return b;
    }
    Code declaration() {
        auto line = token().line;
        bool shared = eat("shared");
        auto type = id();
        Code c(shared ? Op::Shared : Op::Var, line, id(), type);
        if (eat("="))
            c.add(expr());
        return c;
    }
    bool declares() const { return at("shared") || (token().kind == Id && t[pos + 1].kind == Id); }
    Code statement(bool top = false) {
        auto line = token().line;
        Guard g(depth, line);
        if (at("{"))
            return block();
        if (eat("struct")) {
            if (!top)
                fail(line, "struct must be global");
            Code c(Op::Struct, line, id());
            need("{");
            while (!eat("}")) {
                Code f = declaration();
                if (f.op != Op::Var || !f.args.empty())
                    fail(f.line, "expected a plain field");
                c.add(std::move(f));
                need(";");
            }
            eat(";");
            return c;
        }
        if (at("func") || at("extern")) {
            if (!top)
                fail(line, "function must be global");
            bool ext = eat("extern");
            if (!ext)
                need("func");
            else
                eat("func");
            auto name = id();
            std::string type;
            if (token().kind == Id) {
                type = name;
                name = id();
            }
            Code c(ext ? Op::External : Op::Func, line, name, type);
            need("(");
            if (!eat(")")) {
                do {
                    auto arg = id();
                    if (token().kind == Id)
                        c.add(Code(Op::Var, line, id(), arg));
                    else
                        c.add(Code(Op::Var, line, arg));
                } while (eat(","));
                need(")");
            }
            if (ext)
                need(";");
            else
                c.add(block());
            return c;
        }
        if (eat("concurrent")) {
            Code c(Op::Parallel, line);
            c.add(block());
            return c;
        }
        if (at("if") || at("while")) {
            bool cond = eat("if");
            if (!cond)
                need("while");
            Code c(cond ? Op::If : Op::While, line);
            need("(");
            c.add(expr());
            need(")");
            c.add(statement());
            if (cond && eat("else"))
                c.add(statement());
            return c;
        }
        if (eat("for")) {
            Code c(Op::For, line);
            need("(");
            c.add(at(";") ? Code(Op::Block, line) : (declares() ? declaration() : expr()));
            need(";");
            c.add(at(";") ? Code(Op::Boolean, line, "true") : expr());
            need(";");
            c.add(at(")") ? Code(Op::Block, line) : expr());
            need(")");
            c.add(statement());
            return c;
        }
        if (eat("return")) {
            Code c(Op::Return, line);
            if (!at(";"))
                c.add(expr());
            need(";");
            return c;
        }
        Code c = declares() ? declaration() : expr();
        need(";");
        return c;
    }
    void list(Code &c, const std::string &end) {
        if (eat(end))
            return;
        do {
            c.add(expr());
        } while (eat(","));
        need(end);
    }
    Code primary() {
        auto tok = token();
        auto line = tok.line;
        if (eat("(")) {
            auto c = expr();
            need(")");
            return c;
        }
        if (eat("[")) {
            Code c(Op::Matrix, line);
            list(c, "]");
            return c;
        }
        if (at("-") || at("+") || at("!") || at("++") || at("--")) {
            ++pos;
            Code c(tok.s == "-"   ? Op::Neg
                   : tok.s == "+" ? Op::Pos
                   : tok.s == "!" ? Op::Not
                                  : Op::Pre,
                   line, tok.s);
            c.add(expr(10));
            return c;
        }
        if (tok.kind == Number) {
            ++pos;
            bool real = tok.s.find_first_of("xX") == std::string::npos &&
                        tok.s.find_first_of(".eE") != std::string::npos;
            return Code(real ? Op::Real : Op::Integer, line, tok.s);
        }
        if (tok.kind == Quoted) {
            ++pos;
            return Code(Op::Text, line, tok.s);
        }
        if (eat("true") || eat("false"))
            return Code(Op::Boolean, line, tok.s);
        auto name = id();
        if (eat("(")) {
            Code c(Op::Call, line, name);
            list(c, ")");
            return c;
        }
        return Code(Op::Load, line, name);
    }
    Code expr(int prec = 1) {
        Guard g(depth, token().line);
        static const std::map<std::string, std::pair<int, Op>> ops = {
            {"=", {1, Op::Assign}}, {"||", {2, Op::Or}}, {"&&", {3, Op::And}}, {"==", {4, Op::Eq}},
            {"!=", {4, Op::Ne}},    {"<", {5, Op::Lt}},  {"<=", {5, Op::Le}},  {">", {5, Op::Gt}},
            {">=", {5, Op::Ge}},    {"+", {6, Op::Add}}, {"-", {6, Op::Sub}},  {"*", {7, Op::Mul}},
            {"/", {7, Op::Div}},    {"%", {7, Op::Mod}}, {"^", {8, Op::Pow}}};
        Code left = primary();
        for (unsigned n = 0;; n++) {
            auto tok = token();
            if (n >= max_depth)
                fail(tok.line, "expression too long");
            if (at(".") || at("[") || at("++") || at("--")) {
                ++pos;
                Code c(tok.s == "."   ? Op::Field
                       : tok.s == "[" ? Op::Index
                                      : Op::Post,
                       tok.line, tok.s);
                c.add(std::move(left));
                if (c.op == Op::Field)
                    c.name = id();
                if (c.op == Op::Index) {
                    c.add(expr());
                    need("]");
                }
                left = std::move(c);
                continue;
            }
            auto op = ops.find(tok.s);
            if (tok.kind != Symbol || op == ops.end() || op->second.first < prec)
                return left;
            auto [rank, code] = op->second;
            ++pos;
            Code c(code, tok.line);
            if (code == Op::Assign && left.op != Op::Load && left.op != Op::Field &&
                left.op != Op::Index)
                fail(tok.line, "invalid assignment");
            c.add(std::move(left));
            c.add(expr(rank + (code != Op::Assign && code != Op::Pow)));
            left = std::move(c);
        }
    }
};
} // namespace
Bytecode compile(const std::string &source) {
    if (source.size() > max_bytes)
        throw Error("source exceeds 4 MiB");
    Parser p{lex(source)};
    return encode(p.block(true));
}
} // namespace linked
