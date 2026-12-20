#include "snip.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#include <cstdlib>
#else
#define POPEN popen
#define PCLOSE pclose
#include <sys/wait.h>
#endif

void reindex_keys(std::vector<std::pair<std::string, std::string>> &snippets) {
    for (std::size_t i = 0; i < snippets.size(); ++i) {
        snippets[i].first = "Snippet" + std::to_string(i + 1);
    }
}

std::string to_lower(std::string_view s) {
    std::string out(s);
    std::ranges::transform(out, out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

int Snip::print_snippet_row(std::size_t idx, int width) const {
    std::cout << "\033[90m[" << std::setw(width) << idx << "]\033[0m "
              << "\033[1;32m" << snippets[idx].second << "\033[0m\n";

    return 0;
}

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
    if (load_all_snippet() != 0 || snippets_empty()) {
        print_error("No snippets available.");
        return 1;
    }

    const int width = static_cast<int>(std::to_string(snippets.size() - 1).size());
    std::cout << "Saved snippets:\n";
    for (std::size_t i = 0; i < snippets.size(); ++i) {
        if (!snippets[i].second.empty()) {
            print_snippet_row(i, width);
        }
    }

    std::cout << '\n';
    return 0;
}

int Snip::print_snippets(const std::string &tag) {
    if (load_all_snippet() != 0 || snippets_empty()) {
        print_error("No snippets available.");
        return 1;
    }

    if (!snippet_exists(tag)) {
        print_error("No snippets were found.");
        return 1;
    }

    const int width = static_cast<int>(std::to_string(snippets.size() - 1).size());
    for (std::size_t i = 0; i < snippets.size(); ++i) {
        if (snippets[i].second.find(tag) != std::string::npos) {
            print_snippet_row(i, width);
        }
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

int Snip::use_snippet(std::size_t idx) {
    if (load_all_snippet() != 0) {
        print_error("Failed to load snippets from storage.");
        return 1;
    }

    if (snippets.empty()) {
        print_error("No snippets available.");
        return 1;
    }

    if (idx >= snippets.size()) {
        print_error("Invalid snippet index [" + std::to_string(idx) + "] (valid range: 0-" + std::to_string(snippets.size() - 1) + ").");
        return 1;
    }

    const std::string &cmd = snippets[idx].second;
    if (cmd.empty()) {
        print_error("Snippet [" + std::to_string(idx) + "] is empty.");
        return 1;
    }

    std::cout << "\033[90m[" << idx << "] Running:\033[0m \033[1;32m" << cmd << "\033[0m\n";

    std::unique_ptr<FILE, decltype(&PCLOSE)> pipe(POPEN(cmd.c_str(), "r"), &PCLOSE);
    if (!pipe) {
        print_error("Failed to start command: " + std::string(strerror(errno)));
        return 1;
    }

    std::array<char, 4096> buffer{};
    while (std::size_t n = std::fread(buffer.data(), 1, buffer.size(), pipe.get()))
        std::cout.write(buffer.data(), static_cast<std::streamsize>(n));

    if (std::ferror(pipe.get())) {
        print_error("Error while reading command output.");
        return 1;
    }

    const int raw_rc = PCLOSE(pipe.release());
    if (raw_rc == -1) {
        print_error("Failed to close command pipe: " + std::string(strerror(errno)));
        return 1;
    }

#ifndef _WIN32
    const int rc = WIFEXITED(raw_rc) ? WEXITSTATUS(raw_rc) : raw_rc;
#else
    const int rc = raw_rc;
#endif

    if (rc != 0)
        print_error("\nCommand exited with status " + std::to_string(rc) + ".");

    return rc;
}

int Snip::sort_snippets(std::string_view method) {
    if (load_all_snippet() != 0) {
        print_error("Failed to load snippets from storage.");
        return 1;
    }

    if (snippets.size() < 2) {
        print_error("Need at least 2 snippets to sort.");
        return 1;
    }

    if (method == "asc" || method == "az") {
        std::ranges::sort(snippets, [](const auto &a, const auto &b) {
            return to_lower(a.second) < to_lower(b.second);
        });
    } else if (method == "desc" || method == "za") {
        std::ranges::sort(snippets, [](const auto &a, const auto &b) {
            return to_lower(a.second) > to_lower(b.second);
        });
    } else if (method == "len" || method == "length") {
        std::ranges::sort(snippets, [](const auto &a, const auto &b) {
            return a.second.size() < b.second.size();
        });
    } else if (method == "rev" || method == "reverse") {
        std::ranges::reverse(snippets);
    } else {
        print_error("Unknown sort method '" + std::string(method) + "'. Available: asc, desc, len, rev.");
        return 1;
    }

    reindex_keys(snippets);
    return save_all_snippet();
}

int Snip::swap_snippets(std::size_t idx_a, std::size_t idx_b) {
    if (load_all_snippet() != 0) {
        print_error("Failed to load snippets from storage.");
        return 1;
    }

    if (snippets.empty()) {
        print_error("No snippets available.");
        return 1;
    }

    if (idx_a >= snippets.size() || idx_b >= snippets.size()) {
        print_error("Index out of range (valid range: 0-" + std::to_string(snippets.size() - 1) + ").");
        return 1;
    }

    if (idx_a == idx_b) {
        return 0;
    }

    std::swap(snippets[idx_a], snippets[idx_b]);
    reindex_keys(snippets);
    return save_all_snippet();
}

int Snip::delete_snippet(std::size_t idx) {
    if (load_all_snippet() != 0) {
        print_error("Failed to load snippets from storage.");
        return 1;
    }

    if (snippets.empty()) {
        print_error("No snippets available.");
        return 1;
    }

    if (idx >= snippets.size()) {
        print_error("Invalid snippet index [" + std::to_string(idx) +
                    "] (valid range: 0-" + std::to_string(snippets.size() - 1) + ").");
        return 1;
    }

    const std::string removed = snippets[idx].second;
    snippets.erase(snippets.begin() + static_cast<std::ptrdiff_t>(idx));
    reindex_keys(snippets);

    if (save_all_snippet() != 0) {
        print_error("Failed to save snippets.");
        return 1;
    }

    print_success("Deleted [" + std::to_string(idx) + "] '" + removed + "'.");
    return 0;
}
