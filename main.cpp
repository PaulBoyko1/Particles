#include "Engine.h"
#include <charconv>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    std::size_t frames = 0;
    if (argc != 1) {
        if (argc == 3 && std::string_view(argv[1]) == "--frames") {
            const std::string_view value(argv[2]);
            const auto result = std::from_chars(value.data(), value.data() + value.size(), frames);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) frames = 0;
        }
        if (frames == 0) {
            std::cerr << "Usage: program [--frames positive-integer]\n";
            return 2;
        }
    }
    Engine engine;
    engine.run(frames);
    return 0;
}
