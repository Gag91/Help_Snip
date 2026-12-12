#include "snip.hpp"
#include "utils.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

struct Options {
    bool help = false;
    bool license = false;
    bool version = false;
    bool dumpversion = false;
};

struct Flag {
    std::string_view short_name;
    std::string_view long_name;
    bool Options::*field;
};

constexpr std::array flags = {
    Flag{"-h", "--help", &Options::help},
    Flag{"-l", "--license", &Options::license},
    Flag{"-v", "--version", &Options::version},
    Flag{"-dp", "--dumpversion", &Options::dumpversion},
};

int help() {
    constexpr std::string_view text = R"(Help_Snip - Snippet manager
Usage: hsnip <command> [arguments]

Commands:
  add <snippet>       Save a snippet
  del <snippet>       Delete a snippet
  list [filter]       List all saved snippets (or filter by keyword)
  clear [filter]      Clears all snippets (or filter by keyword)

Options:
  -h, --help          Show this help message
  -l, --license       Show license information
  -v, --version       Show version information
      --dumpversion   Show the version number)";
    std::cout << text << '\n';
    return 0;
}

int license() {
    constexpr std::string_view text = R"(MIT License

Copyright (c) 2026 Xavi99

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.)";
    std::cout << text << '\n';
    return 0;
}

int version() {
    constexpr std::string_view text = R"(Help_Snip
Version: 1.0.0
Author: Xavi99
Website: https://github.com/Gag91/Help_Snip
This program is licensed under the MIT License. See "--license" for details.)";
    std::cout << text << '\n';
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc > 1 && std::string_view(argv[1]) == "add") {
        if (argc < 3) {
            print_error("Missing snippet text. Usage: hsnip add <snippet>");
            return 1;
        }

        std::string text;
        for (int i = 2; i < argc; ++i) {
            if (!text.empty())
                text += ' ';
            text += argv[i];
        }

        std::filesystem::create_directories("C:/Help_Snip/data/");
        const std::filesystem::path data_file = "C:/Help_Snip/data/snippets.txt";
        Snip snip(data_file, {});

        if (std::filesystem::exists(data_file) && snip.load_all_snippet() != 0) {
            print_error("Failed to load snippets.");
            return 1;
        }

        if (snip.snippet_exists_exact(text)) {
            print_error("Snippet '" + text + "' already exists.");
            return 1;
        }

        if (snip.save_snippet(text) != 0) {
            print_error("Failed to save snippet to '" + data_file.string() + "'.");
            return 1;
        }
        print_success("Snippet added.");
        return 0;
    }

    if (argc > 1 && std::string_view(argv[1]) == "list") {
        if (!std::filesystem::exists("C:/Help_Snip/data/snippets.txt")) {
            print_error("No saved snippets avaible. Use hsnip add <snip>.");
            return 1;
        }

        std::filesystem::create_directories("C:/Help_Snip/data/");
        const std::filesystem::path data_file = "C:/Help_Snip/data/snippets.txt";

        Snip snip(data_file, {});
        if (snip.load_all_snippet() != 0) {
            print_error("Failed to load snippets.");
            return 1;
        }

        if (argc < 3) {
            return snip.print_snippets();
        }

        std::string text;
        for (int i = 2; i < argc; ++i) {
            if (!text.empty())
                text += ' ';
            text += argv[i];
        }
        return snip.print_snippets(text);
    }

    if (argc > 1 && std::string_view(argv[1]) == "clear") {
        std::filesystem::create_directories("C:/Help_Snip/data/");
        const std::filesystem::path data_file = "C:/Help_Snip/data/snippets.txt";
        Snip snip(data_file, {});
        if (argc < 3) {
            snip.clear_snippets();
            print_success("Cleared all snippets.");
            return 0;
        }

        std::string text;
        for (int i = 2; i < argc; ++i) {
            if (!text.empty())
                text += ' ';
            text += argv[i];
        }

        if (std::filesystem::exists(data_file) && snip.load_all_snippet() != 0) {
            print_error("Failed to load snippets.");
            return 1;
        }

        int count = snip.clear_snippets_if([&](const auto &s) {
            return s.second.find(text) != std::string::npos;
        });

        if (count != 0)
            return count;

        print_success("Snippets cleared.");
        return 0;
    }

    if (argc > 1 && std::string_view(argv[1]) == "del") {
        if (argc < 3) {
            print_error("Missing snippet text. Usage: hsnip del <snippet>");
            return 1;
        }

        std::filesystem::create_directories("C:/Help_Snip/data/");
        const std::filesystem::path data_file = "C:/Help_Snip/data/snippets.txt";
        Snip snip(data_file, {});

        std::string text;
        for (int i = 2; i < argc; ++i) {
            if (!text.empty())
                text += ' ';
            text += argv[i];
        }

        if (std::filesystem::exists(data_file) && snip.load_all_snippet() != 0) {
            print_error("Failed to load snippets.");
            return 1;
        }

        if (!snip.snippet_exists_exact(text)) {
            print_error("Snippet '" + text + "' does not exist.");
            return 1;
        }

        int count = snip.clear_snippets_if([&](const auto &s) {
            return s.second == text;
        });

        if (count != 0)
            return count;

        print_success("Snippet deleted.");
        return 0;
    }

    Options opts;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const auto it = std::find_if(flags.begin(), flags.end(), [&](const Flag &flag) {
            return arg == flag.short_name || arg == flag.long_name;
        });
        if (it == flags.end()) {
            print_error("Unknown flag '" + std::string(arg) + "'. Use '--help' for available options.");
            return 1;
        }
        opts.*(it->field) = true;
    }

    if (argc < 2 || opts.help)
        return help();
    if (opts.license)
        return license();
    if (opts.version)
        return version();
    if (opts.dumpversion) {
        std::cout << "1.0.0\n";
        return 0;
    }

    return 0;
}