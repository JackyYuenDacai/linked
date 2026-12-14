#include "linked.hpp"
#include <cstdlib>
#include <iostream>

using namespace linked;
int checks = 0;
void check(bool ok, const std::string &name) {
    if (!ok) {
        std::cerr << "FAILED: " << name << "\n";
        std::exit(1);
    }
    ++checks;
}
template <class F> void rejects(F f, const std::string &msg) {
    try {
        f();
    } catch (const Error &e) {
        check(std::string(e.what()).find(msg) != std::string::npos, e.what());
        return;
    }
    check(false, "expected " + msg);
}
int main() {
    Options opts;
    opts.natives["twice"] = [](const std::vector<Value> &v) {
        return Value::integer(int(v.at(0).number * 2));
    };
    opts.args = {"17"};
    auto run = [&](const std::string &s) { return execute(compile(s), opts); };
    auto expect = [&](const std::string &s, const std::string &answer) {
        auto got = run(s).output;
        check(got == answer, s + " got: " + got);
    };
    expect("print(2+3*4, 2^3^2, -7/2, 7%3, 1e2+.25);", "14 512 -3 1 100.25\n");
    expect("print(!false, true || 1/0, false && missing(), 1<=2 && 4!=5);",
           "true true false true\n");
    expect("print(f(6));func int f(int x){if(x<2)return 1;else return x*f(x-1);}", "720\n");
    expect("int i=0;while(i<3)i++;for(int j=0;j<2;++j){i=i*2;}print(i);", "12\n");
    expect("int a=5;{print(a);int a=3;print(a);}print(a);", "0\n3\n5\n");
    expect("struct P{int x;matrix y;} P p=P(3,[1,2]);p.y[0]++;print(p.x,p.y*2,dot(p.y,[3,4]));",
           "3 [4, 4] 14\n");
    expect("extern int twice(int x);print(twice(int(arg(0))),argc());", "34 1\n");
    expect(R"(string s="if"+";";print(s,len(s),s[1],0xFF,true);)", "if; 3 f 255 true\n");
    expect("shared int n=0;int x=2;concurrent{{for(int i=0;i<2000;i++)n++;}{for(int "
           "i=0;i<2000;i++)++n;} x++;}print(n,x);",
           "4000 2\n");
    check(run("int a=1;int b=a++;").globals.at("b").number == 1, "postincrement");
    rejects([&] { run("int x=;"); }, "line 1");
    rejects([&] { run("int x=1;\nx=1/0;"); }, "line 2");
    rejects([&] { run("byte b=256;"); }, "range");
    rejects([&] { run("matrix m=[1]; m[1]=3;"); }, "index");
    rejects([&] { run("int n=2147483647;n++;"); }, "overflow");
    rejects([&] { run("struct A{A a;} A x;"); }, "recursive");
    rejects([&] { run("print(1,2);/*"); }, "comment");
    rejects([&] { run("func f(){return f();} f();"); }, "depth");
    expect("float f=1.5; byte b=0x01;bool ok=b<2;print(f*2,b,ok);", "3 1 true\n");
    expect("struct S{int x;} S a=S(2); S b=a;b.x++;print(a.x,b.x);", "2 3\n");
    expect("shared int a;concurrent{concurrent{a++;a++;}a++;}print(a);", "3\n");
    rejects([&] { run("extern x(); x();"); }, "unbound");
    rejects([&] { run("dot([1],[1,2]);"); }, "equal-length");
    opts.output_limit = 4;
    rejects([&] { run("print(1234);"); }, "output limit");
    opts.output_limit = 1024;
    opts.steps = 100;
    rejects([&] { run("while(true){}"); }, "limit");
    rejects([&] { run("concurrent{while(true){}while(true){}}"); }, "limit");
    auto bytes = compile("print(22);");
    for (size_t i = 0; i < bytes.size(); i++)
        rejects([&] { execute(Bytecode(bytes.begin(), bytes.begin() + i)); }, "");
    bytes[4] = 255;
    rejects([&] { execute(bytes); }, "opcode");
    std::cout << checks << " checks passed\n";
}
