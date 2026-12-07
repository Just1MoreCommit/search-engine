# Local File & Code Search Engine (C++17): Team Guide

Single source of truth for our 4-person DSA project: architecture, build, Git workflow, shared contracts.

## 1. Overview

A local search engine that indexes text/source directories, saves the index to a compact binary file, and serves search results through a lightweight web UI.

- **Language:** C++17 (`std::filesystem`, `std::chrono`, `std::vector`, `std::string` allowed for plumbing).
- **Custom DSA (built from scratch):** HashSet (stop-words), HashTable (inverted index, separate chaining), MinHeap (Top-K), Trie (autocomplete), BKTree + Levenshtein DP (typo tolerance).
- **Features:** BM25 ranking, Boolean queries (`AND`, `OR`, `NOT`), `"exact phrase"` search, Trie autocomplete, BK-Tree "Did you mean?", query latency telemetry.
- **Timeline:** 10-14 days, MVP freeze on Day 6.

## 2. Build (no package manager)

CMake + vendored single-header libs in `third_party/`: `httplib.h` (cpp-httplib v0.18.7) and `json.hpp` (nlohmann/json v3.11.3). Compiles offline after cloning.

**Prerequisites:** Windows: Visual Studio (Desktop development with C++) or MSYS2 MinGW-w64, plus CMake 3.16+. Linux: g++/clang++, cmake, make or ninja. VS Code: C/C++ and CMake Tools extensions.

```bash
cmake -B build                 # configure once
cmake --build build -j         # compile (re-run after edits)
./build/search_engine --index /path/to/folder --out data/index.bin
./build/search_engine --serve 8080 --index-file data/index.bin   # http://localhost:8080
```

With MSVC the binary is at `.\build\Debug\search_engine.exe` (or `Release`).

## 3. Repository Layout

```
CMakeLists.txt  .gitignore  PROJECT_GUIDE.md
third_party/  httplib.h, json.hpp
web/          index.html            (Member 4)
data/         generated index.bin (git-ignored)
include/
  types.h          FROZEN shared structs
  hash_set.h       Member 1
  parser.h         Member 1
  hash_table.h     Member 2
  index.h          Member 2
  min_heap.h       Member 3
  query_engine.h   Member 3
  trie.h           Member 4
  bk_tree.h        Member 4
src/
  main.cpp         Member 4 (CLI + HTTP server)
  parser.cpp       Member 1
  index.cpp        Member 2
  query_engine.cpp Member 3
  trie.cpp         Member 4
  bk_tree.cpp      Member 4
tests/
  mock_index.h     10-doc hardcoded index for independent testing
```

**First step for everyone:** clone, run `cmake -B build && cmake --build build`, and confirm the binary prints `Ready` before writing any logic.

## 4. Git Workflow

| Member | Branch | Owned files |
|---|---|---|
| 1 | `feat/parser` | `include/hash_set.h`, `include/parser.h`, `src/parser.cpp` |
| 2 | `feat/index` | `include/hash_table.h`, `include/index.h`, `src/index.cpp` |
| 3 | `feat/query-engine` | `include/min_heap.h`, `include/query_engine.h`, `src/query_engine.cpp` |
| 4 | `feat/ui-autocomplete` | `include/trie.h`, `include/bk_tree.h`, `src/trie.cpp`, `src/bk_tree.cpp`, `src/main.cpp`, `web/index.html` |

**Golden rules**

1. Never push directly to `main`. Work on your feature branch and open a PR.
2. Never edit someone else's files.
3. `include/types.h` is frozen. To change it, tell the group first, merge that small change to `main`, and have everyone pull.
4. Sync daily:
   ```bash
   git checkout main
   git pull origin main
   git checkout feat/your-branch
   git merge main
   ```
5. Never wait on a teammate to test. Use `tests/mock_index.h`.

```bash
git checkout -b feat/your-branch
git add include/your_file.h src/your_file.cpp
git commit -m "feat(index): implement separate chaining hash table resize"
git push -u origin feat/your-branch
```

## 5. Shared Contract

See `include/types.h`: `Token`, `Posting`, `DocMetadata`, `SearchResult`, `QueryResponse`. All modules communicate only through these structs. Each module's public interface is already declared in its header. Implement it and add private members as needed, but don't change public signatures without team sync.

## 6. Role Specs

### Member 1: Crawler, Tokenizer, Snippets (HashSet)

- **Walking:** `recursive_directory_iterator` with `skip_permission_denied`. Extensions: `.txt .md .cpp .h .hpp .c .py .js .ts .html .css .json .csv`. Skip dirs: `.git node_modules build .vscode __pycache__ bin obj`. Skip files larger than 5 MB.
- **Tokenizing:** keep ASCII alphanumerics, lowercase them; spaces, punctuation and `_` are delimiters (`max_heap_size` -> `max`, `heap`, `size`). Drop tokens shorter than 2 chars and stop-words. Position counting must be consistent between indexing and query parsing. No stemming.
- **Snippets:** first case-insensitive match of any query term, 60 chars before + 100 after, `\n`/`\r` replaced with spaces.
- **HashSet:** FNV-1a, open addressing or separate chaining, ~100 English stop-words.

### Member 2: Indexing & Binary Persistence (HashTable)

- **HashTable:** FNV-1a 64-bit, separate chaining, 4096 initial buckets, double + rehash when size / buckets > 0.75, expose `forEach` or an iterator.
- **Index:** sequential `docId` from 0; group a document's tokens into term -> positions, then append `Posting{docId, tf, positions}`. Posting lists stay sorted by docId automatically.
- **index.bin format:**
  - Header: `"SRCH"`, `uint32 totalDocs`, `double avgDocLength`, `uint32 totalTerms`.
  - Forward index, per doc: `docId`, `wordCount`, length-prefixed `fileName`, length-prefixed `filePath`.
  - Inverted index, per term: length-prefixed term, `uint32 postingCount`, then per posting `docId`, `termFreq`, `uint32 posCount`, raw `uint32` positions.

### Member 3: Query Engine & BM25 (MinHeap)

- **Parsing:** extract `"quoted phrases"` first; detect uppercase `AND` / `OR` / `NOT`; plain multi-word queries default to OR.
- **Merges (two-pointer, O(A+B)):** AND = intersection, OR = union, `A NOT B` = difference.
- **Phrase:** intersect the phrase words' posting lists, then check positional adjacency (word k at pos(word 0) + k).
- **BM25:** `IDF(t) = ln((N - n(t) + 0.5) / (n(t) + 0.5) + 1)`; `score(d, Q) = sum over t of IDF(t) * f(t,d)(k1 + 1) / (f(t,d) + k1(1 - b + b * |d| / avgdl))`, with `k1 = 1.5`, `b = 0.75`.
- **Top-K:** MinHeap with the lowest score at the root; pop when size > K; at the end pop all and reverse. Time `search()` with `high_resolution_clock` to fill `latencyUs`.

### Member 4: Autocomplete, Typos, Server, UI (Trie + BKTree)

- **Trie:** built at server startup from `getVocabulary()`; nodes hold `children[36]` (a-z, 0-9), `isEndOfWord`, `frequency`; `suggest` returns the top 5 by frequency.
- **BKTree:** 2-row Levenshtein DP; children keyed by edit distance; only recurse into edges in `[d - r, d + r]`; best = smallest distance, tie-break by frequency. Query it only when `totalMatches == 0` or a query word isn't in the index.
- **CLI:** `--index <dir> --out <file>` builds and saves the index, printing build time and doc count; `--serve <port> --index-file <file>` loads it, builds the Trie and BKTree, and starts the server.
- **API:**
  - `GET /` serves `web/index.html`.
  - `GET /api/suggest?prefix=<str>` returns a JSON array of strings.
  - `GET /api/search?q=<str>` returns:
    ```json
    {
      "latency_us": 384.5,
      "total": 42,
      "did_you_mean": "",
      "results": [
        {"file_name": "query_engine.cpp", "file_path": "/projects/dsa/src/query_engine.cpp",
         "score": 8.412, "snippet": "...computes BM25 relevance score..."}
      ]
    }
    ```
- **Frontend:** single self-contained HTML file; 150 ms debounced autocomplete dropdown; "Found N results in X ms"; clickable "Did you mean" banner; result cards with file name, path, score badge, and snippet.

## 7. Roadmap

| Days | Milestone | Deliverables |
|---|---|---|
| 1-2 | Setup & core DSA | Freeze `types.h` and CMake. M1: HashSet + crawler + tokenizer. M2: HashTable + unit test. M3: MinHeap + BM25 on `mock_index.h`. M4: Trie + basic `index.html`. |
| 3-5 | End-to-end MVP | M1+M2: indexing and `index.bin` save/load on a real folder (2,000+ files). M3: BM25 + AND/OR on the real index. M4: httplib endpoints + live autocomplete. |
| 6 | MVP freeze | Full search works in the browser. Tag `v1.0-mvp`. |
| 7-8 | Advanced features | M3: phrase + NOT. M4: BKTree + UI polish. M1: highlighted snippets. M2: optimize load time. |
| 9-10 | Benchmarks & viva | Stress-test on 10,000+ files, record metrics, rehearse demo queries, everyone can explain their DSA's complexity. |

**Cut-list if behind on Day 7, in order:** (1) NOT operator, (2) BKTree. Keep HashTable, MinHeap, Trie, BM25, binary persistence, and the web UI.

## 8. Benchmarks & Demo

Record: corpus size (files, raw MB, unique terms), offline index build time, startup load time (should be under 1 s), average query latency over 10 queries.

Demo queries:

1. A ranked 2-3 word query, top result in under 1 ms.
2. `hash AND table NOT test`
3. `"inverted index"`
4. Typing `alg` to show autocomplete.
5. `algoritm` to trigger "Did you mean?".
