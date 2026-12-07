#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Member 4: Prefix autocomplete.
class Trie {
public:
    void insert(const std::string& word, uint32_t frequency);
    std::vector<std::string> suggest(const std::string& prefix, uint32_t limit = 5) const;
};
