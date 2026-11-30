#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "common.h"
#include "index.h"
#include "linear.h"

// Returns true if both result lists have the same papers, order, and exact scores
bool sameResults(const std::vector<Result>& a, const std::vector<Result>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (int i = 0; i < (int)a.size(); i++) {
        if (a[i].paper != b[i].paper || a[i].score != b[i].score) {
            return false;
        }
    }
    return true;
}

// Counts how many postings the indexed search reads for one query
long long postingsVisited(const HashTable& table, const std::string& query) {
    std::vector<std::string> words = tokenize(query);
    long long total = 0;
    for (int w = 0; w < (int)words.size(); w++) {
        bool repeated = false;
        for (int k = 0; k < w; k++) {
            if (words[k] == words[w]) {
                repeated = true;
            }
        }
        const std::vector<Posting>* p = lookupTerm(table, words[w]);
        if (!repeated && p != nullptr) {
            total += (long long)p->size();
        }
    }
    return total;
}

// Counts the total number of words in all titles and abstracts (what the linear scan reads per query)
long long totalWords(const std::vector<Paper>& papers) {
    long long total = 0;
    for (const Paper& p : papers) {
        total += (long long)tokenize(p.title + " " + p.abstractText).size();
    }
    return total;
}

// Estimates the index's memory in bytes: bucket array, entries, and posting lists
long long estimateIndexBytes(const HashTable& table) {
    long long bytes = (long long)table.bucketCount * (long long)sizeof(TermEntry*);
    for (int b = 0; b < table.bucketCount; b++) {
        for (TermEntry* e = table.buckets[b]; e != nullptr; e = e->next) {
            bytes += (long long)sizeof(TermEntry) + (long long)e->postings.capacity() * (long long)sizeof(Posting);
        }
    }
    return bytes;
}

// Returns milliseconds between two time points
double msBetween(std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

// Times each query on its own at one dataset size, prints a table, and saves a per-query CSV
void perQueryBreakdown(const std::vector<Paper>& papers, const std::vector<std::string>& queries,
                       int indexedRepeats, int linearRepeats, const std::string& csvFile, long long& checksum) {
    std::ofstream csv(csvFile);
    if (!csv) {
        std::cerr << "Error: could not write " << csvFile << "\n";
        return;
    }
    int n = (int)papers.size();
    HashTable table;
    initTable(table, 16);
    buildIndex(papers, table);

    csv << "query,results,postings_read,indexed_ms,linear_ms,speedup\n";
    std::cout << "\nPer-query breakdown at " << n << " papers\n";
    std::cout << std::left << std::setw(37) << "Query" << std::setw(9) << "Results" << std::setw(15) << "Postings read"
              << std::setw(13) << "Indexed ms" << std::setw(12) << "Linear ms" << "Speedup\n";

    for (const std::string& q : queries) {
        int results = (int)search(q, table, n).size();
        long long postings = postingsVisited(table, q);

        auto i0 = std::chrono::steady_clock::now();
        for (int r = 0; r < indexedRepeats; r++) {
            checksum += (long long)search(q, table, n).size();
        }
        auto i1 = std::chrono::steady_clock::now();
        double indexedMs = msBetween(i0, i1) / indexedRepeats;

        auto l0 = std::chrono::steady_clock::now();
        for (int r = 0; r < linearRepeats; r++) {
            checksum += (long long)linearSearch(q, papers).size();
        }
        auto l1 = std::chrono::steady_clock::now();
        double linearMs = msBetween(l0, l1) / linearRepeats;

        double speedup = linearMs / indexedMs;
        std::cout << std::setw(37) << ("\"" + q + "\"") << std::setw(9) << results << std::setw(15) << postings
                  << std::setprecision(4) << std::setw(13) << indexedMs
                  << std::setprecision(2) << std::setw(12) << linearMs
                  << std::setprecision(0) << speedup << "x\n";
        csv << "\"" << q << "\"," << results << "," << postings << "," << indexedMs << ","
            << linearMs << "," << speedup << "\n";
    }
    freeTable(table);
}

// Runs and times both searches at several dataset sizes, prints a table, and saves a CSV file
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./benchmark <data file> [output csv]\n";
        return 1;
    }
    std::string dataFile = argv[1];
    std::string csvFile = "results/benchmark.csv";
    if (argc >= 3) {
        csvFile = argv[2];
    }

    std::vector<Paper> all;
    int badLines = 0;
    if (!loadPapers(dataFile, all, badLines)) {
        std::cerr << "Error: could not open " << dataFile << "\n";
        return 1;
    }
    std::ofstream csv(csvFile);
    if (!csv) {
        std::cerr << "Error: could not write " << csvFile << " (does the results/ folder exist?)\n";
        return 1;
    }

    std::vector<int> sizes = {1000, 5000, 10000, 50000};
    std::vector<std::string> queries = {
        "graph", "neural network", "hash table collision", "shortest path", "dynamic programming",
        "data", "quantum", "sort merge quick heap", "the method", "cluster classification regression"
    };
    const int buildRepeats = 3;
    const int indexedRepeats = 200;
    const int linearRepeats = 3;

    csv << "papers,total_words,build_ms,index_kb,indexed_ms_per_query,linear_ms_per_query,speedup,avg_postings_read,words_examined,identical\n";
    std::cout << "Loaded " << all.size() << " papers from " << dataFile << "\n"
              << queries.size() << " queries; indexed repeats " << indexedRepeats
              << ", linear repeats " << linearRepeats << ", build repeats " << buildRepeats << "\n\n";
    std::cout << std::left << std::setw(8) << "Papers" << std::setw(12) << "Build ms" << std::setw(11) << "Index KB"
              << std::setw(14) << "Indexed ms/q" << std::setw(13) << "Linear ms/q" << std::setw(10) << "Speedup"
              << std::setw(15) << "Postings read" << std::setw(15) << "Words examined" << "Identical\n";
    std::cout << std::fixed;

    long long checksum = 0;
    for (int size : sizes) {
        if (size > (int)all.size()) {
            std::cout << "Skipping " << size << ": file has only " << all.size() << " papers\n";
            continue;
        }
        std::vector<Paper> papers(all.begin(), all.begin() + size);
        int n = (int)papers.size();

        HashTable table;
        double buildTotal = 0.0;
        for (int r = 0; r < buildRepeats; r++) {
            auto start = std::chrono::steady_clock::now();
            initTable(table, 16);
            buildIndex(papers, table);
            auto end = std::chrono::steady_clock::now();
            buildTotal += msBetween(start, end);
            if (r < buildRepeats - 1) {
                freeTable(table);
            }
        }
        double buildMs = buildTotal / buildRepeats;

        bool identical = true;
        long long postings = 0;
        for (const std::string& q : queries) {
            if (!sameResults(search(q, table, n), linearSearch(q, papers))) {
                identical = false;
                std::cout << "MISMATCH at " << size << " papers for query \"" << q << "\"\n";
            }
            postings += postingsVisited(table, q);
        }
        double avgPostings = (double)postings / queries.size();
        long long words = totalWords(papers);

        auto i0 = std::chrono::steady_clock::now();
        for (int r = 0; r < indexedRepeats; r++) {
            for (const std::string& q : queries) {
                checksum += (long long)search(q, table, n).size();
            }
        }
        auto i1 = std::chrono::steady_clock::now();
        double indexedMs = msBetween(i0, i1) / (indexedRepeats * (double)queries.size());

        auto l0 = std::chrono::steady_clock::now();
        for (int r = 0; r < linearRepeats; r++) {
            for (const std::string& q : queries) {
                checksum += (long long)linearSearch(q, papers).size();
            }
        }
        auto l1 = std::chrono::steady_clock::now();
        double linearMs = msBetween(l0, l1) / (linearRepeats * (double)queries.size());

        double indexKb = estimateIndexBytes(table) / 1024.0;
        double speedup = linearMs / indexedMs;

        std::cout << std::setw(8) << n << std::setprecision(2) << std::setw(12) << buildMs
                  << std::setprecision(0) << std::setw(11) << indexKb
                  << std::setprecision(4) << std::setw(14) << indexedMs
                  << std::setprecision(2) << std::setw(13) << linearMs
                  << std::setprecision(0) << std::setw(10) << speedup
                  << std::setprecision(1) << std::setw(15) << avgPostings
                  << std::setw(15) << words << (identical ? "yes" : "NO") << "\n";
        csv << n << "," << words << "," << buildMs << "," << indexKb << "," << indexedMs << ","
            << linearMs << "," << speedup << "," << avgPostings << "," << words << ","
            << (identical ? "yes" : "no") << "\n";

        freeTable(table);
    }

    perQueryBreakdown(all, queries, indexedRepeats, linearRepeats, "results/per_query.csv", checksum);
    
    std::cout << "\nChecksum (ignore, keeps the compiler from skipping searches): " << checksum << "\n";
    std::cout << "Saved results to " << csvFile << "\n";
    return 0;
}