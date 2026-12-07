#pragma once
#include <cstdint>
#include <string>

// Member 4: Levenshtein typo correction.
class BKTree {
public:
    void insert(const std::string& word, uint32_t frequency);
    // Returns best correction within maxDist (typically 1 or 2), or "" if none
    std::string findBestMatch(const std::string& queryWord, uint32_t maxDist = 2) const;
};
