#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

class Snip {
  private:
    const std::filesystem::path data_file;
    std::vector<std::pair<std::string, std::string>> snippets;

  public:
    Snip(const std::filesystem::path data_file, std::vector<std::pair<std::string, std::string>> snippets) : data_file(data_file), snippets(snippets) {
        for (std::size_t i = 0; i < snippets.size(); ++i) {
            snippets[i].first = "Snippet" + std::to_string(i);
        }
    }
    ~Snip() = default;

    int print_snippets();
    int print_snippets(const std::string &tag);

    int save_snippet(const std::string &snip);
    int load_snippet(const std::string &snip);

    int save_all_snippet();
    int load_all_snippet();

    int clear_snippets();

    bool snippet_exists(const std::string &snip);
    bool snippet_exists_exact(const std::string &snip);
    bool snippets_empty();

    const std::filesystem::path get_data_file() const noexcept;
    std::vector<std::pair<std::string, std::string>> get_snippets() const noexcept;
};