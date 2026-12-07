#pragma once
#include "types.h"
#include "index.h"
#include "parser.h"
#include <string>
#include <vector>

// Member 3: Boolean merge, Phrase search, BM25.
class QueryEngine {
public:
    QueryEngine(const SearchIndex& index, const Parser& parser);

    // Executes keyword, boolean (AND/OR/NOT), or "exact phrase" query
    QueryResponse search(const std::string& rawQuery, uint32_t topK = 10) const;
};
