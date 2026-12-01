# Research Document Search Engine (C++)

A menu-driven C++ search engine that finds and ranks research-paper records by keyword using a hand-built hash-table inverted index and TF-IDF scoring.

**Team:** Uriel Olayinka, Shang-Yun Hsieh

## Data format

One paper per line, with fields separated by `|`:

```text
id|title|abstract|category
```

A line is skipped and counted as a bad line if it does not have exactly four fields or has an empty ID or title. A trailing `|` with an empty category (for example, `id|title|abstract|`) also counts as a bad line. Empty lines are ignored.

### Dataset

All data is synthetic and was created by the team with `tools/generate_data.cpp` (fixed seed 42), because the course dataset was not provided. No third-party data or licenses apply. Each paper has a 3–5 word title and a 20–40 word abstract drawn from a 74-word vocabulary (60 computer-science terms and 14 common filler words), about 34 words per paper on average.

| File | Papers | Purpose |
|---|---|---|
| `data/sample_small.txt` | 10 | Hand-checkable results |
| `data/malformed.txt` | 3 valid, 5 invalid lines | Loader error handling |
| `data/empty.txt` | 0 | Empty input |
| `data/sample_5000.txt` | 5,000 | Default data and larger tests |
| `data/sample_50000.txt` | 50,000 | Benchmark (generate with `make data`) |

## Build

### Using make (macOS / Linux)

```bash
make            # build ./searchengine
make test       # build and run all unit tests
make tools      # build the benchmark and data tools
make data       # generate data/sample_50000.txt
make bench      # regenerate every file in results/
make clean      # remove compiled files
```

If `make` is not available (for example on Windows), use the g++ commands below.

Run from the project root. On macOS or Linux:

```bash
g++ -std=c++17 -O2 src/*.cpp -o searchengine
./searchengine
```

On Windows PowerShell:

```powershell
g++ -std=c++17 -O2 .\src\*.cpp -o .\searchengine.exe
.\searchengine.exe
```

The program loads `data/sample_5000.txt` on start. Use menu option 1 to load another file, such as `data/sample_small.txt`. Option 2 searches with OR matching, option 4 runs the linear OR search, option 5 requires all query terms (AND), and option 6 suggests vocabulary words for a prefix. Ranked searches display up to the top 10 results.

## Current Progress

Completed:
- Loading pipe-delimited paper records, with bad-line detection and counting
- Hash-table inverted index and TF-IDF ranked search (`src/index.cpp`)
- Linear-scan search that uses no index and returns identical results (`src/linear.cpp`)
- Benchmark comparing both searches at four dataset sizes (`tools/benchmark.cpp`, results in `results/`)
- Command-line menu: load a file, search, list loaded papers
- Sample data, a synthetic data generator, and unit tests
- Menu options for indexed OR search, linear OR search, AND search, autocomplete, and saving/loading the index
- Trie-based prefix autocomplete built from the currently loaded papers

## Known Limitations

- Search does not use stemming, so words such as `graph` and `graphs` are treated as different terms.
- The regular indexed and linear-search modes use OR matching; use the separate AND mode to require every query term.
- Stop words are not removed from documents or queries.
- The included paper records are synthetic because the course dataset has not been provided.
- The index is rebuilt whenever a data file is loaded, unless a saved index is loaded with menu option 8. Saved indexes are text files and are only accepted for the exact papers they were saved with.
- Input fields cannot contain an escaped `|` character.
- The benchmark always writes its per-query table to `results/per_query.csv`, so running it on another data file overwrites the saved results (restore them with `git checkout -- results/`).

## Testing

### Unit tests

Five test programs in `tests/` check the core functions directly. Each prints `PASS` or `FAIL` for every check. Run from the project root.

On macOS or Linux:

```bash
g++ -std=c++17 -Wall -Isrc src/index.cpp src/loader.cpp tests/test_hash.cpp -o test_hash
./test_hash
g++ -std=c++17 -Wall -Isrc src/index.cpp src/loader.cpp tests/test_index.cpp -o test_index
./test_index
g++ -std=c++17 -Wall -Isrc src/index.cpp src/loader.cpp tests/test_search.cpp -o test_search
./test_search
g++ -std=c++17 -Wall -Isrc src/index.cpp src/loader.cpp src/linear.cpp tests/test_linear.cpp -o test_linear
./test_linear
g++ -std=c++17 -Wall -Isrc src/index.cpp src/loader.cpp tests/test_saveload.cpp -o test_saveload
./test_saveload
```

On Windows PowerShell, use the same commands with `.exe` output names (for example `-o test_hash.exe`, then `.\test_hash.exe`).

Expected: 7 checks pass in `test_hash`, 10 in `test_index`, 9 in `test_search`, 22 in `test_linear` (which checks that the indexed and linear searches return identical results), and 15 in `test_saveload`.

### Menu tests

The following tests were run through the program's menu. Actual results matched the expected results in each case.

| Test | Input or scenario | Expected result | Actual result | Pass/Fail |
| ---- | ----------------- | --------------- | ------------- | --------- |
| Normal search | Load `data/sample_small.txt`; search for `graph` | P002 first (score ≈ 3.6119), followed by P001 and P009 tied (score ≈ 1.2040 each) | P002 first; P001 and P009 tied at the expected scores | Pass |
| Empty query (boundary) | Load `data/sample_small.txt`; submit an empty search query | Return 0 results | 0 results | Pass |
| No-match search | Load `data/sample_small.txt`; search for `zzznomatch` | Return 0 results | 0 results | Pass |
| Invalid records | Load `data/malformed.txt` | Load 3 valid papers and report 5 skipped bad lines | 3 papers loaded; 5 bad lines skipped | Pass |
| Empty input | Load `data/empty.txt`; search for `anything` | Load 0 papers and return 0 results | 0 papers loaded; 0 results | Pass |
| Larger input | Load `data/sample_5000.txt`; search for `graph` | Load 5,000 papers and display no more than 10 matching results | 5,000 papers loaded; up to 10 matching results displayed | Pass |

Expected results were determined by inspecting the test files and applying the documented loading and search behavior. For the `graph` query, the term appears three times in P002 and once each in P001 and P009. It occurs in three papers total, so its IDF for this ten-paper dataset is `ln(10/3) ≈ 1.2040`; multiplying by term frequency gives P002 ≈ 3.6119 and P001/P009 ≈ 1.2040 each. `data/malformed.txt` contains three valid records and five invalid nonempty lines, while `data/empty.txt` contains no records. Other search expectations were based on whether query terms occur in the loaded records and the program's 10-result display limit.

One design issue checked was how an empty search query behaves: it returns zero results without a separate explanation in the interface. The test confirmed this behavior, and it is documented in the boundary case above. No unresolved failures were observed in the cases tested.

## Complexity

N = number of papers, T = total words in all titles and abstracts, V = distinct words, q = distinct query words, P = total length of the query words' posting lists, r = number of matching papers. Word length is assumed to be bounded.

| Operation | Time | Extra space |
|---|---|---|
| Hash table insert / lookup | Θ(1) average, Θ(V) worst | — |
| Build index (`buildIndex`) | Θ(T) average | Θ(V + T) for the index |
| Indexed search (`search`) | Θ(N + P + r log r) | Θ(N + r) |
| Linear-scan search (`linearSearch`) | Θ(q·T + r log r) | Θ(q·r) |
| Merge sort of results | Θ(r log r) | Θ(r) |
| Save / load index | Θ(V + T) | Θ(V + T) |

## Algorithm comparison (benchmark)

The benchmark runs the indexed search and the linear-scan search on the same 10 queries at 1,000, 5,000, 10,000, and 50,000 papers. Before timing, it checks that both return identical results (same papers, order, and scores). It reports index build time, approximate index memory, average milliseconds per query, postings read by the indexed search, and words examined by the linear search.

### Reproducing the results

To time building, saving, and loading the index:
```bash
g++ -std=c++17 -Wall -Wextra -O2 -Isrc src/index.cpp src/loader.cpp tools/time_saveload.cpp -o time_saveload
./time_saveload data/sample_50000.txt results/saveload_50000.csv
```

1. Generate the 50,000-paper file (not stored in the repo because of its size). The generator uses a fixed seed, so the first 5,000 papers are identical to `data/sample_5000.txt`:
   ```bash
   g++ -std=c++17 -O2 tools/generate_data.cpp -o generate_data
   ./generate_data 50000 data/sample_50000.txt
   ```
2. Build and run the benchmark (takes under a minute):
   ```bash
   mkdir -p results
   g++ -std=c++17 -Wall -Wextra -O2 -Isrc src/index.cpp src/loader.cpp src/linear.cpp tools/benchmark.cpp -o benchmark
   ./benchmark data/sample_50000.txt | tee results/benchmark_output.txt
   ```
   Results are saved to `results/benchmark.csv`.

Each size uses the first N papers of the 50,000-paper file. Indexed search is repeated 200 times per query and linear search 3 times, and the average time per query is reported. Index build is repeated 3 times.

### Our results

Measured on Apple M1, 16 GB RAM, Apple clang version 17.0.0, `-O2`:

| Papers | Build (ms) | Index (KB) | Indexed (ms/query) | Linear (ms/query) | Speedup | Identical |
|---|---|---|---|---|---|---|
| 1,000 | 2.31 | 333 | 0.0997 | 1.86 | 19× | yes |
| 5,000 | 11.40 | 1,413 | 0.4927 | 9.37 | 19× | yes |
| 10,000 | 22.78 | 2,821 | 0.9807 | 18.58 | 19× | yes |
| 50,000 | 114.26 | 17,413 | 5.1524 | 95.09 | 18× | yes |

A per-query breakdown at 50,000 papers is saved to `results/per_query.csv`.

Timings vary between machines and runs; the trends (both grow linearly with the number of papers, and the indexed search is about 18–19× faster on this data) should hold.

## External Resources and Acknowledgments

- djb2 string hash function by Daniel J. Bernstein, used in `hashWord`.
- TF-IDF weighting as described in C. D. Manning, P. Raghavan, and H. Schütze, *Introduction to Information Retrieval*, Cambridge University Press, 2008, Chapter 6.
- C++ Standard Library only; no external libraries. The hash table and merge sort are implemented by hand.
- All data is synthetic, created with `tools/generate_data.cpp`.
- AI assistance was used during development; each team member's report documents how it was used and checked.
