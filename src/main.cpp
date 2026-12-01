#include "common.h"
#include "index.h"
#include "linear.h"
#include "trie.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <chrono>

namespace {

constexpr int kInitialBuckets = 1024;
constexpr size_t kMaxResults = 10;

void printMenu() {
    std::cout << "\n=== Research Document Search Engine ===\n"
              << "1. Load papers from file\n"
              << "2. Search papers by keyword\n"
              << "3. List loaded papers\n"
              << "4. Search papers by keyword (linear scan, no index)\n"
              << "5. Search papers containing all query words (AND)\n"
              << "6. Autocomplete a word prefix\n"
              << "7. Save index to file\n"
              << "8. Load saved index from file\n"
              << "0. Exit\n"
              << "Select an option: ";
}

// Throws away the old index and builds a new one from the loaded papers
void rebuildIndex(HashTable& table, const std::vector<Paper>& papers) {
    freeTable(table);
    initTable(table, kInitialBuckets);
    buildIndex(papers, table);
}

void rebuildTrie(Trie& trie, const std::vector<Paper>& papers) {
    trie = Trie{};
    for (const Paper& paper : papers) {
        for (const std::string& word : tokenize(paper.title + " " + paper.abstractText)) {
            trie.insert(word);
        }
    }
}

// Prints how many results were found, how long the search took, and the top results
void printResults(const std::vector<Result>& results, const std::vector<Paper>& papers, double ms) {
    std::cout << "Found " << results.size() << " result(s) in "
              << std::fixed << std::setprecision(3) << ms << " ms";
    if (results.size() > kMaxResults) {
        std::cout << " (showing top " << kMaxResults << ")";
    }
    std::cout << ":\n";
    for (size_t i = 0; i < results.size() && i < kMaxResults; ++i) {
        const Paper& paper = papers[results[i].paper];
        std::cout << "Score: " << std::setprecision(4) << results[i].score
                  << " | ID: " << paper.id
                  << " | Title: " << paper.title
                  << " | Category: " << paper.category << '\n';
    }
}

}  // namespace

int main() {
    std::vector<Paper> papers;
    int badLines = 0;

    HashTable table{};
    initTable(table, kInitialBuckets);
    Trie trie;

    const std::string defaultFile = "data/sample_5000.txt";
    if (loadPapers(defaultFile, papers, badLines)) {
        rebuildIndex(table, papers);
        rebuildTrie(trie, papers);
        std::cout << "Loaded " << papers.size() << " papers from " << defaultFile
                  << " (skipped bad lines: " << badLines << ").\n";
    } else {
        std::cout << "Error: could not load default file '" << defaultFile << "'.\n";
    }

    while (true) {
        printMenu();
        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0) {
            std::cout << "Exiting...\n";
            break;
        } else if (choice == 1) {
            std::string path;
            std::cout << "Enter file path (e.g., data/sample_5000.txt): ";
            if (!std::getline(std::cin, path)) break;

            int currentBad = 0;
            if (loadPapers(path, papers, currentBad)) {
                badLines = currentBad;
                rebuildIndex(table, papers);
                rebuildTrie(trie, papers);
                std::cout << "Loaded " << papers.size() << " papers "
                          << "(skipped bad lines: " << badLines << ").\n";
            } else {
                std::cout << "Error: Could not open file '" << path << "'.\n";
            }
        } else if (choice == 2) {
            std::string query;
            std::cout << "Enter search query: ";
            if (!std::getline(std::cin, query)) break;

            auto start = std::chrono::steady_clock::now();
            const auto results = search(query, table, static_cast<int>(papers.size()));
            auto end = std::chrono::steady_clock::now();
            printResults(results, papers, std::chrono::duration<double, std::milli>(end - start).count());
        } else if (choice == 3) {
            std::cout << "Total loaded papers: " << papers.size() << '\n';
            for (const Paper& paper : papers) {
                std::cout << "[" << paper.id << "] " << paper.title
                          << " (" << paper.category << ")\n";
            }
        } else if (choice == 4) {
            std::string query;
            std::cout << "Enter search query: ";
            if (!std::getline(std::cin, query)) break;

            auto start = std::chrono::steady_clock::now();
            const auto results = linearSearch(query, papers);
            auto end = std::chrono::steady_clock::now();
            printResults(results, papers, std::chrono::duration<double, std::milli>(end - start).count());
        } else if (choice == 5) {
            std::string query;
            std::cout << "Enter AND search query: ";
            if (!std::getline(std::cin, query)) break;

            auto start = std::chrono::steady_clock::now();
            const auto results = searchAnd(query, table, static_cast<int>(papers.size()));
            auto end = std::chrono::steady_clock::now();
            printResults(results, papers, std::chrono::duration<double, std::milli>(end - start).count());
        } else if (choice == 6) {
            std::string prefix;
            std::cout << "Enter autocomplete prefix: ";
            if (!std::getline(std::cin, prefix)) break;

            if (tokenize(prefix).empty()) {
                std::cout << "Please enter a prefix.\n";
                continue;
            }
            const std::vector<std::string> suggestions = trie.autocomplete(prefix);
            if (suggestions.empty()) {
                std::cout << "No suggestions found.\n";
            } else {
                std::cout << "Suggestions:\n";
                for (const std::string& suggestion : suggestions) {
                    std::cout << "- " << suggestion << '\n';
                }
            }
        } else if (choice == 7) {
            std::string path;
            std::cout << "Enter file path to save the index (e.g., data/sample_5000.idx): ";
            if (!std::getline(std::cin, path)) break;
            if (saveIndex(table, papers, path)) {
                std::cout << "Saved index (" << table.size << " words) to '" << path << "'.\n";
            } else {
                std::cout << "Error: could not write '" << path << "'.\n";
            }
        } else if (choice == 8) {
            std::string path;
            std::cout << "Enter saved index file path (e.g., data/sample_5000.idx): ";
            if (!std::getline(std::cin, path)) break;
            auto start = std::chrono::steady_clock::now();
            bool ok = loadIndex(table, papers, path);
            auto end = std::chrono::steady_clock::now();
            if (ok) {
                std::cout << "Loaded saved index (" << table.size << " words) in " << std::fixed << std::setprecision(3)
                          << std::chrono::duration<double, std::milli>(end - start).count() << " ms.\n";
            } else {
                std::cout << "Error: could not load '" << path
                          << "' (missing, corrupted, or saved for different papers). Keeping the current index.\n";
            }
        } else {
            std::cout << "Unknown option. Try again.\n";
        }
    }

    freeTable(table);
    return 0;
}
