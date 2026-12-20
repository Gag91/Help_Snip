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
    int print_snippet_row(std::size_t idx, int width) const;

    int sort_snippets(std::string_view method);
    int swap_snippets(std::size_t idx_a, std::size_t idx_b);

    int save_snippet(const std::string &snip);
    int load_snippet(const std::string &snip);

    int save_all_snippet();
    int load_all_snippet();

    int clear_snippets();
    int delete_snippet(std::size_t idx);

    template <typename Predicate>
    int clear_snippets_if(Predicate pred) {
        if (load_all_snippet() != 0) {
            return 1;
        }

        const auto removed = std::erase_if(snippets, pred);
        if (removed == 0) {
            return 1;
        }

        for (std::size_t i = 0; i < snippets.size(); ++i) {
            snippets[i].first = "Snippet" + std::to_string(i + 1);
        }

        return save_all_snippet();
    }

    bool snippet_exists(const std::string &snip);
    bool snippet_exists_exact(const std::string &snip);
    bool snippets_empty();

    const std::filesystem::path get_data_file() const noexcept;
    std::vector<std::pair<std::string, std::string>> get_snippets() const noexcept;

    int use_snippet(std::size_t idx);
};