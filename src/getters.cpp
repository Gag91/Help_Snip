#include "snip.hpp"

const std::filesystem::path Snip::get_data_file() const noexcept {
    return data_file;
}

std::vector<std::pair<std::string, std::string>> Snip::get_snippets() const noexcept {
    return snippets;
}