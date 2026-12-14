#include "values.hpp"
#include <atomic>
#include <future>
#include <memory>
#include <mutex>

namespace linked {
Value Value::integer(int n) {
    Value v;
    v.number = n;
    return v;
}
Value Value::real(double n) {
    Value v;
    v.type = "float";
    v.number = n;
    return v;
}
Value Value::string(std::string s) {
    Value v;
    v.type = "string";
    v.text = std::move(s);
    return v;
}
std::string Value::str() const {
    if (type == "string")
        return text;
    if (type == "bool")
        return number ? "true" : "false";
    if (detail::numeric(*this)) {
        std::ostringstream out;
        out << std::setprecision(15) << number;
        return out.str();
    }
    std::string s = type == "matrix" ? "[" : type + "{";
    for (auto &v : items) {
        if (s.size() > 1)
            s += ", ";
        s += v.str();
    }
    for (auto &[k, v] : fields) {
        if (s.back() != '{')
            s += ", ";
        s += k + ": " + v.str();
    }
    return s + (type == "matrix" ? "]" : "}");
}

using namespace detail;
namespace {
using Lock = std::lock_guard<std::mutex>;
struct State {
    const Options &opts;
    std::atomic<uint64_t> remaining;
    std::map<std::string, const Code *> structs, functions;
    std::mutex access;
    std::string output;
    State(const Options &o) : opts(o), remaining(o.steps) {}
    void tick(unsigned line, uint64_t cost = 1) {
        auto budget = remaining.load(std::memory_order_relaxed);
        do {
            if (budget < cost)
                fail(line, "instruction limit exceeded");
        } while (
            !remaining.compare_exchange_weak(budget, budget - cost, std::memory_order_relaxed));
    }
    void chargeCopy(const Value &value, unsigned line) {
        tick(line, 1 + value.text.size() / 64 + value.items.size());
        for (auto &field : value.fields)
            chargeCopy(field.second, line);
    }
};
struct Cell {
    bool shared;
    Value value;
};
using Scope = std::map<std::string, std::shared_ptr<Cell>>;
struct Returned {
    Value value;
};
struct Machine {
    State &state;
    std::vector<Scope> scopes;
    unsigned depth = 0;
    bool parallel = false;
    Value zero(const std::string &type, unsigned line, unsigned level = 0) {
        state.tick(line);
        Value v;
        if (type.empty())
            return v;
        v.type = type;
        if (numeric(v) || type == "string" || type == "matrix")
            return v;
        if (level > 24)
            fail(line, "recursive or deeply nested struct");
        auto it = state.structs.find(type);
        if (it == state.structs.end())
            fail(line, "unknown type " + type);
        for (auto &f : it->second->args) {
            if (v.fields.count(f.name))
                fail(f.line, "duplicate field " + f.name);
            v.fields.emplace(f.name, zero(f.type, f.line, level + 1));
        }
        return v;
    }
    Value convert(Value v, const std::string &type, unsigned line) {
        if (type.empty() || v.type == type)
            return v;
        if (type == "int")
            return Value::integer(checked(number(v, line), line));
        if (type == "bool")
            return boolean(number(v, line) != 0);
        if (type == "float")
            return Value::real(number(v, line));
        if (type == "byte") {
            int n = checked(number(v, line), line);
            if (n < 0 || n > 255)
                fail(line, "byte out of range");
            auto b = Value::integer(n);
            b.type = type;
            return b;
        }
        auto it = state.structs.find(type);
        if (it != state.structs.end() && it->second->args.size() == 1) {
            auto &f = it->second->args[0];
            auto obj = zero(type, line);
            obj.fields[f.name] = convert(std::move(v), f.type, line);
            return obj;
        }
        fail(line, "cannot assign " + v.type + " to " + type);
    }
    void declare(const Code &c) {
        if (scopes.back().count(c.name))
            fail(c.line, "duplicate variable " + c.name);
        scopes.back()[c.name] =
            std::make_shared<Cell>(Cell{c.op == Op::Shared, zero(c.type, c.line)});
    }
    Cell &lookup(const Code &c) {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            auto found = it->find(c.name);
            if (found != it->end())
                return *found->second;
        }
        fail(c.line, "undefined variable " + c.name);
    }
    static size_t index(const Value &v, size_t n, unsigned line) {
        auto d = number(v, line);
        if (d != std::floor(d) || d < 0 || d >= double(n))
            fail(line, "index out of range");
        return size_t(d);
    }
    // Evaluate user expressions before locking, then resolve the path against the latest value.
    Value update(const Code &c) {
        const Code *base = &c.args[0];
        std::vector<const Code *> path;
        while (base->op == Op::Field || base->op == Op::Index) {
            path.push_back(base);
            base = &base->args[0];
        }
        if (base->op != Op::Load)
            fail(c.line, "expected assignable variable");
        auto &cell = lookup(*base);
        std::reverse(path.begin(), path.end());
        std::vector<Value> offsets;
        for (auto p : path)
            if (p->op == Op::Index)
                offsets.push_back(eval(p->args[1]));
        auto rhs = c.op == Op::Assign ? eval(c.args[1]) : Value::integer(c.name == "++" ? 1 : -1);
        Lock lock(state.access);
        Value *target = &cell.value;
        size_t i = 0;
        for (auto p : path) {
            if (p->op == Op::Index)
                target = &target->items[index(offsets[i++], target->items.size(), p->line)];
            else {
                if (!target->fields.count(p->name))
                    fail(p->line, "unknown field " + p->name);
                target = &target->fields.at(p->name);
            }
        }
        if (c.op != Op::Assign)
            rhs = calculate(Op::Add, *target, rhs, c.line);
        bool element = !path.empty() && path.back()->op == Op::Index;
        if (element && !numeric(rhs))
            fail(c.line, "matrix element must be numeric");
        if (!element)
            rhs = convert(std::move(rhs), target->type, c.line);
        std::swap(*target, rhs);
        return c.op == Op::Post ? rhs : *target;
    }
    Value invoke(const Code &c) {
        auto line = c.line;
        const auto &name = c.name;
        std::vector<Value> args;
        for (auto &arg : c.args)
            args.push_back(eval(arg));
        auto count = [&](size_t n) {
            if (args.size() != n)
                fail(line, name + " expects " + std::to_string(n) + " argument(s)");
        };
        auto fn = state.functions.find(name);
        if (fn != state.functions.end()) {
            auto &f = *fn->second;
            count(f.args.size() - (f.op == Op::Func));
            Machine child{state, {scopes.front(), {}}, depth, parallel};
            for (size_t i = 0; i < args.size(); ++i) {
                auto &p = f.args[i];
                args[i] = convert(std::move(args[i]), p.type, line);
                if (!child.scopes.back()
                         .emplace(p.name, std::make_shared<Cell>(Cell{false, args[i]}))
                         .second)
                    fail(line, "duplicate parameter");
            }
            if (f.op == Op::Func) {
                Value ret;
                try {
                    child.eval(f.args.back());
                } catch (Returned &r) {
                    ret = std::move(r.value);
                }
                return convert(std::move(ret), f.type, line);
            }
            auto native = state.opts.natives.find(name);
            if (native != state.opts.natives.end())
                return convert(native->second(args), f.type, line);
        }
        auto def = state.structs.find(name);
        if (def != state.structs.end()) {
            auto &fields = def->second->args;
            count(fields.size());
            auto obj = zero(name, line);
            for (size_t i = 0; i < args.size(); ++i)
                obj.fields[fields[i].name] = convert(std::move(args[i]), fields[i].type, line);
            return obj;
        }
        if (name == "print" || name == "printHelloWorld") {
            std::string s;
            if (name == "printHelloWorld") {
                count(0);
                s = "Hello World";
            }
            for (size_t i = 0; i < args.size(); ++i) {
                if (i)
                    s += ' ';
                s += args[i].str();
                if (s.size() >= state.opts.output_limit)
                    fail(line, "output limit exceeded");
            }
            s += '\n';
            Lock lock(state.access);
            if (s.size() > state.opts.output_limit - state.output.size())
                fail(line, "output limit exceeded");
            state.output += s;
            return {};
        }
        if (name == "arg") {
            count(1);
            auto &a = state.opts.args;
            return Value::string(a[index(args[0], a.size(), line)]);
        }
        if (name == "argc") {
            count(0);
            return Value::integer(int(state.opts.args.size()));
        }
        if (name == "string") {
            count(1);
            return Value::string(args[0].str());
        }
        if (name == "int" || name == "byte" || name == "float" || name == "bool") {
            count(1);
            if (args[0].type == "string")
                args[0] = parseNumber(args[0].text, name == "float", line);
            return convert(std::move(args[0]), name, line);
        }
        if (name == "len") {
            count(1);
            auto &a = args[0];
            if (a.type != "matrix" && a.type != "string")
                fail(line, "len expects matrix or string");
            return Value::integer(int(a.type == "matrix" ? a.items.size() : a.text.size()));
        }
        if (name == "dot") {
            count(2);
            auto &x = args[0];
            auto &y = args[1];
            if (x.type != "matrix" || y.type != "matrix" || x.items.size() != y.items.size())
                fail(line, "dot expects equal-length matrices");
            Value sum;
            for (size_t i = 0; i < x.items.size(); ++i)
                sum =
                    calculate(Op::Add, sum, calculate(Op::Mul, x.items[i], y.items[i], line), line);
            return sum;
        }
        fail(line, "unknown function or unbound external " + name);
    }
    void concurrent(const Code &block) {
        auto &jobs = block.args;
        if (jobs.empty())
            return;
        const auto workers =
            std::min<size_t>(parallel ? 1 : std::clamp(state.opts.threads, 1u, 32u), jobs.size());
        std::atomic<size_t> next{0};
        auto worker = [&] {
            for (;;) {
                size_t i = next.fetch_add(1);
                if (i >= jobs.size())
                    break;
                Machine child{state, scopes, depth, true};
                {
                    Lock lock(state.access);
                    for (auto &scope : child.scopes)
                        for (auto &entry : scope)
                            if (!entry.second->shared) {
                                state.chargeCopy(entry.second->value, block.line);
                                entry.second = std::make_shared<Cell>(*entry.second);
                            }
                }
                child.scopes.emplace_back();
                try {
                    child.statement(jobs[i]);
                } catch (const Returned &) {
                    fail(jobs[i].line, "return cannot cross concurrent block");
                }
            }
        };
        std::vector<std::future<void>> pool;
        for (size_t j = 1; j < workers; ++j)
            pool.push_back(std::async(std::launch::async, worker));
        worker();
        for (auto &task : pool)
            task.get();
    }
    static bool variable(const Code &c) { return c.op == Op::Var || c.op == Op::Shared; }
    void statement(const Code &c) {
        scopes.emplace_back();
        if (variable(c))
            declare(c);
        eval(c);
        scopes.pop_back();
    }
    void block(const Code &c) {
        for (auto &child : c.args)
            if (variable(child))
                declare(child);
        for (auto &child : c.args)
            eval(child);
    }
    Value eval(const Code &c) {
        auto line = c.line;
        state.tick(line);
        if (++depth > 192)
            fail(line, "call depth exceeded");
        struct Leave {
            unsigned &d;
            ~Leave() { --d; }
        } leave{depth};
        auto &a = c.args;
        auto test = [&](size_t i) { return number(eval(a[i]), line) != 0; };
        switch (c.op) {
        case Op::Block:
            scopes.emplace_back();
            block(c);
            scopes.pop_back();
            return {};
        case Op::Var:
        case Op::Shared:
            if (!a.empty()) {
                auto value = convert(eval(a[0]), c.type, line);
                auto &cell = lookup(c);
                Lock lock(state.access);
                cell.value = std::move(value);
            }
            return {};
        case Op::Func:
        case Op::External:
        case Op::Struct:
            return {};
        case Op::If:
            if (test(0))
                statement(a[1]);
            else if (a.size() == 3)
                statement(a[2]);
            return {};
        case Op::While:
            while (test(0))
                statement(a[1]);
            return {};
        case Op::For:
            scopes.emplace_back();
            if (variable(a[0]))
                declare(a[0]);
            for (eval(a[0]); test(1); eval(a[2]))
                statement(a[3]);
            scopes.pop_back();
            return {};
        case Op::Parallel:
            concurrent(a[0]);
            return {};
        case Op::Return:
            throw Returned{a.empty() ? Value{} : eval(a[0])};
        case Op::Integer:
        case Op::Real:
            return parseNumber(c.name, c.op == Op::Real, line);
        case Op::Text:
            state.tick(line, 1 + c.name.size() / 64);
            return Value::string(c.name);
        case Op::Boolean:
            return boolean(c.name == "true");
        case Op::Matrix: {
            Value v;
            v.type = "matrix";
            for (auto &arg : a) {
                Value x = eval(arg);
                number(x, line);
                v.items.push_back(std::move(x));
            }
            return v;
        }
        case Op::Load: {
            auto &cell = lookup(c);
            Lock lock(state.access);
            state.chargeCopy(cell.value, line);
            return cell.value;
        }
        case Op::Call:
            return invoke(c);
        case Op::Field: {
            auto obj = eval(a[0]);
            if (!obj.fields.count(c.name))
                fail(line, "unknown field " + c.name);
            return std::move(obj.fields.at(c.name));
        }
        case Op::Index: {
            auto v = eval(a[0]);
            auto off = eval(a[1]);
            if (v.type == "string")
                return Value::string(v.text.substr(index(off, v.text.size(), line), 1));
            return std::move(v.items[index(off, v.items.size(), line)]);
        }
        case Op::Assign:
        case Op::Pre:
        case Op::Post:
            return update(c);
        case Op::Neg:
        case Op::Pos: {
            auto v = eval(a[0]);
            return result((c.op == Op::Neg ? -1 : 1) * number(v, line), v.type == "float", line);
        }
        case Op::Not:
            return boolean(!test(0));
        case Op::Or:
            return boolean(test(0) || test(1));
        case Op::And:
            return boolean(test(0) && test(1));
        default: {
            auto lhs = eval(a[0]);
            auto rhs = eval(a[1]);
            return calculate(c.op, lhs, rhs, line);
        }
        }
    }
};
} // namespace
Result execute(const Bytecode &binary, const Options &options) {
    auto code = decode(binary);
    State state(options);
    for (auto &c : code.args) {
        if (c.op == Op::Struct || c.op == Op::Func || c.op == Op::External) {
            if (state.structs.count(c.name) || state.functions.count(c.name))
                fail(c.line, "duplicate definition " + c.name);
            (c.op == Op::Struct ? state.structs : state.functions)[c.name] = &c;
        }
    }
    Machine vm{state, {{}}};
    try {
        vm.block(code);
    } catch (const Returned &) {
        throw Error("return outside function");
    }
    Result result;
    result.output = std::move(state.output);
    for (auto &[name, cell] : vm.scopes.front())
        result.globals.emplace(name, std::move(cell->value));
    return result;
}
} // namespace linked
