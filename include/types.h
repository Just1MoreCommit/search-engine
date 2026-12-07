#pragma once
#include <cstdint>
#include <string>
#include <vector>

// FROZEN shared contract. Do NOT edit without team sync (see PROJECT_GUIDE.md).

struct Token {
    std::string term;
    uint32_t position; // 0-indexed word offset within the document
};

struct Posting {
    uint32_t docId;
    uint32_t termFreq;
    std::vector<uint32_t> positions; // Sorted ascending for phrase search
};

struct DocMetadata {
    uint32_t docId;
    std::string fileName;
    std::string filePath;
    uint32_t wordCount;
};

struct SearchResult {
    uint32_t docId;
    double score;
    std::string fileName;
    std::string filePath;
    std::string snippet;
};

struct QueryResponse {
    double latencyUs;
    uint32_t totalMatches;
    std::string didYouMean; // Empty if exact matches exist
    std::vector<SearchResult> results;
};
