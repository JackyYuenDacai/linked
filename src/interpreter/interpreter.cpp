#include "linked.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
namespace {
linked::Bytecode read(const std::string &path) {
    std::ifstream file;
    if (path != "-") {
        file.open(std::filesystem::u8path(path), std::ios::binary);
        if (!file)
            throw linked::Error("cannot open " + path);
    }
    auto &in = path == "-" ? std::cin : file;
    linked::Bytecode data;
    char buf[8192];
    while (in.read(buf, sizeof buf) || in.gcount()) {
        data.insert(data.end(), buf, buf + in.gcount());
        if (data.size() > 4194304)
            throw linked::Error("input exceeds 4 MiB");
    }
    if (!in.eof())
        throw linked::Error("input read error");
    return data;
}
void usage() {
    std::cerr << "interpreter compile SOURCE OUTPUT\ninterpreter run SOURCE [ARGS...]\ninterpreter "
                 "exec BYTECODE [ARGS...]\nUse - to read from stdin.\n";
}
} // namespace
#ifdef _MSC_VER
int wmain(int argc, wchar_t **wide) {
    std::vector<std::string> argv;
    for (int i = 0; i < argc; ++i)
        argv.push_back(std::filesystem::path(wide[i]).u8string());
#else
int main(int argc, char **raw) {
    std::vector<std::string> argv(raw, raw + argc);
#endif
    try {
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        if (argc < 3) {
            usage();
            return argc == 2 && std::string(argv[1]) == "--help" ? 0 : 2;
        }
        std::string cmd = argv[1];
        bool legacy = argc == 3 && cmd != "compile" && cmd != "exec" && cmd != "run";
        if (cmd == "compile" && argc != 4) {
            usage();
            return 2;
        }
        if (!legacy && cmd != "compile" && cmd != "exec" && cmd != "run") {
            usage();
            return 2;
        }
        std::string path = argv[legacy ? 1 : 2];
        auto bytes = read(path);
        if (cmd != "exec")
            bytes = linked::compile(std::string(bytes.begin(), bytes.end()));
        if (legacy || cmd == "compile") {
            std::string out = argv[legacy ? 2 : 3];
            auto destination = std::filesystem::u8path(out);
            if (std::filesystem::exists(destination) && path != "-" &&
                std::filesystem::equivalent(std::filesystem::u8path(path), destination))
                throw linked::Error("source and output must differ");
            std::ofstream f(destination, std::ios::binary);
            f.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
            f.close();
            if (!f)
                throw linked::Error("cannot write " + out);
        } else {
            linked::Options options;
            options.args.assign(argv.begin() + 3, argv.end());
            std::cout << linked::execute(bytes, options).output;
        }
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "linked: " << ex.what() << "\n";
        return 1;
    }
}
