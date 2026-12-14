# Linked

Linked 采用 [GNU 通用公共许可证第 2 版](LICENSE)（仅限第 2 版，`GPL-2.0-only`）。

Linked 是面向 LinkedProcess 的小型计算语言。C++17 编译器将源码编译成结构化字节码，运行库负责校验、执行并返回输出和全局变量。命令行程序与嵌入式应用共用同一运行库。

## 从源码构建

在仓库根目录执行以下命令。需要 CMake 3.15+、C++17 编译器和线程库。以下路径适用于 Windows x64、Visual Studio 2022 和 PowerShell。

```powershell
cmake -S . -B build/vs -G "Visual Studio 17 2022" -A x64
cmake --build build/vs --config Release
ctest --test-dir build/vs -C Release --output-on-failure
$vm = ".\build\vs\Release\interpreter.exe"
& $vm run examples/original.linked
& $vm compile examples/square.linked build/square.lbc
& $vm exec build/square.lbc 12
& $vm run examples/parallel.linked
```

这三次执行依次输出 `25 15 16`、`144` 和 `3 [4, 9, 16]`。在单配置生成器上可用 `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`，再运行 `cmake --build build` 和 `ctest --test-dir build`。可执行文件为 `build/interpreter`。

- `interpreter compile 源文件 输出文件` 编译。原来的双文件参数形式也会编译。
- `interpreter run 源文件 [参数...]` 编译并执行。
- `interpreter exec 字节码 [参数...]` 直接执行。三个命令都接受 `-` 作为标准输入。
- 源码用 UTF-8，支持行注释和块注释。程序通过 `print` 输出，错误写到标准错误并以非零状态退出。运行失败时丢弃本次已缓冲的输出。

## 语言

[最初的设计示例](examples/original.linked) 保留了原来的语句，并在结尾打印可验证的结果。

```cpp
struct Pixel { matrix channels; }
Pixel p = [1, 2, 3];
p.channels[1]++;
print(dot(p.channels, [2, 3, 4]), factorial(5));

func int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}
```

| 语法 | 含义 |
| --- | --- |
| int、byte、float、bool | 有符号 32 位整数、0 到 255 的字节、双精度浮点、布尔。整数支持十进制和 0x 十六进制。超范围和除零报错 |
| string | 双引号字符串，支持转义、拼接、按字节读取和 len |
| matrix | 一维数值序列。下标从 0 开始，支持逐元素运算、标量广播和等长向量的 dot |
| struct | 按值复制。通过类型名按声明顺序构造。单字段结构体可由该字段值直接初始化 |
| func、extern | 顶层定义，允许前向调用、递归和可选的参数及返回值类型。extern 由宿主注册或由内置函数提供 |
| if / else、while、for、return | 条件、循环和函数返回。变量在当前块入口获得零值，初始化表达式按书写顺序执行，内层允许遮蔽外层 |
| shared、concurrent | 标记共享变量，在本机并发执行直接子语句并等待全部结束 |

运算符从低到高为赋值 `=`、`||`、`&&`、`== !=`、`< <= > >=`、`+ -`、`* / %`、幂 `^`、一元 `+ - ! ++ --`、字段、下标和后置自增减。赋值和幂为右结合，逻辑运算短路，整数除法向零取整。圆括号可改变运算顺序。

内置函数有 `print`、`printHelloWorld`、`len`、`dot`、`argc()`、`arg(i)` 与 `int/float/byte/bool/string` 转换。参数是字符串，下标从 0 开始。

[并发示例](examples/parallel.linked) 将各个任务的结果写入不同的共享下标。普通变量在每个分支中按值复制。共享变量的单次读、写、前后置自增减各自加锁。`n = n + 1` 包含两次独立访问，计数请用 `n++`。并发打印的行顺序不确定。用大括号把多条语句归为一个分支。嵌套并发块在当前工作线程依次执行，避免递归创建线程。跨机器分发由 LinkedProcess 在完整程序的粒度上完成。

## 将运行库嵌入 C++17

在 CMake 中通过 `add_subdirectory` 引入此工程，链接 `linked_runtime`，包含 [linked.hpp](include/linked.hpp)。

```cpp
#include <linked.hpp>
#include <iostream>

int main() {
    linked::Options opts;
    opts.natives["twice"] = [](const std::vector<linked::Value>& args) {
        return linked::Value::real(2 * args.at(0).number);
    };
    auto bytes = linked::compile("extern twice(float n); float x=twice(21); print(x);");
    auto result = linked::execute(bytes, opts);
    std::cout << result.output;
    return result.globals.at("x").number == 42 ? 0 : 1;
}
```

每次 execute 创建独立状态，语言错误抛出 `linked::Error`。外部回调可能在多个线程中被调用，宿主负责同步、校验和异常处理。

## 字节码和边界

v1 头为十六进制 `4c 4e 4b 01`。指令按前序排列。每条含 1 字节操作码、行号、名称、类型、子指令数量，随后为子指令。整数元数据为小端 uint32，字符串带 uint32 字节长度。操作码定义在 [code.hpp](src/code.hpp)。文件只保留指令、字面量、标识符和行号。字节码可以还原业务逻辑，请像保护源码一样保护它。

源码和字节码分别上限 4 MiB。默认每次运行有 100 万计算预算，复制字符串、矩阵和结构体也会消耗预算。默认输出 1 MiB，4 个线程，最多 32 个线程。可通过 Options 调整。运行库有递归和结构深度限制，类型与名称主要在运行时检查。执行不受信任程序时需要额外的操作系统级隔离。
