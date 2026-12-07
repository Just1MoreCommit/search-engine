#pragma once
#include "types.h"
#include "hash_table.h"
#include <string>
#include <utility>
#include <vector>

// Member 2: Inverted/Forward Index + Binary I/O.
class SearchIndex {
public:
    // Adds a tokenized document to the inverted & forward indexes
    void addDocument(const std::string& fileName,
                     const std::string& filePath,
                     const std::vector<Token>& tokens);

    // O(1) average lookup; returns nullptr if term does not exist
    const std::vector<Posting>* getPostings(const std::string& term) const;

    // Metadata lookups for BM25 and UI display
    const DocMetadata& getDocMetadata(uint32_t docId) const;
    uint32_t getTotalDocs() const;
    double getAvgDocLength() const;

    // Returns all (term, totalCorpusFreq) pairs so Member 4 can build Trie & BK-Tree
    std::vector<std::pair<std::string, uint32_t>> getVocabulary() const;

    // Binary persistence
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);
};
