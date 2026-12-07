#pragma once
#include "types.h"
#include <string>
#include <vector>

// Member 1: Directory walker, tokenizer, snippets.
class Parser {
public:
    Parser(); // Populates custom HashSet with ~100 common English stop-words

    // Recursively collects valid file paths from rootDir
    std::vector<std::string> collectFiles(const std::string& rootDir) const;

    // Reads a file and returns normalized (term, position) tokens
    std::vector<Token> tokenizeFile(const std::string& filePath) const;

    // Tokenizes a raw search query string (preserves order)
    std::vector<std::string> tokenizeQuery(const std::string& text) const;

    // Extracts a ~160-char preview snippet around the first matched term
    std::string extractSnippet(const std::string& filePath,
                               const std::vector<std::string>& queryTerms) const;
};
