#include "snip.hpp"
#include "utils.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int Snip::save_snippet(const std::string &snip) {
    std::error_code ec;
    const bool data_file_exists = std::filesystem::exists(data_file, ec);
    if (ec || (data_file_exists && load_all_snippet() != 0)) {
        return 1;
    }

    std::string key = "Snippet" + std::to_string(snippets.size() + 1);
    snippets.emplace_back(key, snip);
    return save_all_snippet();
}

int Snip::load_snippet(const std::string &snip) {
    auto res = hp::load(data_file.string(), snip);
    if (!res) {
        return 1;
    }
    std::cout << *res << '\n';
    return 0;
}

int Snip::save_all_snippet() {
    return hp::save<std::string>(data_file.string(), snippets) ? 0 : 1;
}

int Snip::load_all_snippet() {
    std::ifstream file(data_file);
    if (!file.is_open()) {
        return 1;
    }

    snippets.clear();
    std::string line;
    while (std::getline(file, line)) {
        std::size_t pos = line.find(": ");
        if (pos != std::string::npos) {
            snippets.emplace_back(line.substr(0, pos), line.substr(pos + 2));
        }
    }

    return 0;
}

int Snip::print_snippets() {
    load_all_snippet();
    if (snippets_empty()) {
        print_error("No snippets avaibles.");
        return 1;
    }

    std::cout << "Saved snippets:\n";
    for (const auto &s : snippets)
        std::cout << " - " << "\033[1;32m" << s.second << "\033[0m" << '\n';

    std::cout << '\n';
    return 0;
}

int Snip::print_snippets(const std::string &tag) {
    load_all_snippet();

    if (snippets_empty()) {
        print_error("No snippets avaibles.");
        return 1;
    }

    if (!snippet_exists(tag)) {
        print_error("No snippets was found.");
        return 1;
    }

    std::cout << "Saved snippets:\n";
    for (const auto &s : snippets) {
        if (s.second.find(tag) != std::string::npos)
            std::cout << " - " << "\033[1;32m" << s.second << "\033[0m" << '\n';
    }

    std::cout << '\n';
    return 0;
}

int Snip::clear_snippets() {
    std::fstream file(data_file, std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        return 1;
    }
    file.close();
    snippets.clear();
    return 0;
}

bool Snip::snippet_exists(const std::string &snip) {
    return std::ranges::any_of(snippets, [&snip](const auto &snippet) -> bool { return snippet.second.find(snip) != std::string::npos; });
}

bool Snip::snippet_exists_exact(const std::string &snip) {
    return std::ranges::any_of(snippets, [&snip](const auto &snippet) -> bool { return snippet.second == snip; });
}

bool Snip::snippets_empty() {
    return std::ranges::none_of(snippets, [](const auto &s) { return !s.second.empty(); });
}