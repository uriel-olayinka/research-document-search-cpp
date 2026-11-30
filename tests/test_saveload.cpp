#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include "index.h"

// Prints PASS or FAIL for one check
void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS: " : "FAIL: ") << name << "\n";
}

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

// Writes text to a file
void writeText(const std::string& filename, const std::string& text) {
    std::ofstream out(filename);
    out << text;
}

// Reads a whole file into a string
std::string readText(const std::string& filename) {
    std::ifstream in(filename);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Loads a data file and builds its index
void loadAndBuild(const std::string& filename, std::vector<Paper>& papers, HashTable& table) {
    int badLines = 0;
    loadPapers(filename, papers, badLines);
    initTable(table, 16);
    buildIndex(papers, table);
}

int main() {
    const std::string saved = "tmp_index_small.txt";
    const std::string savedLarge = "tmp_index_large.txt";
    const std::string broken = "tmp_index_broken.txt";

    std::vector<Paper> small;
    HashTable original;
    loadAndBuild("data/sample_small.txt", small, original);
    int n = (int)small.size();

    check(saveIndex(original, small, saved), "save index for sample_small");
    HashTable loaded;
    initTable(loaded, 16);
    check(loadIndex(loaded, small, saved), "load the saved index");
    check(loaded.size == original.size, "loaded index has the same number of words");
    std::vector<std::string> queries = {"graph", "autocomplete", "method", "graph tree", "a sort", "search", "zzznomatch", ""};
    bool allSame = true;
    for (const std::string& q : queries) {
        if (!sameResults(search(q, original, n), search(q, loaded, n))) {
            allSame = false;
        }
    }
    check(allSame, "loaded index gives identical results on 8 queries");

    std::vector<Paper> large;
    HashTable largeOriginal;
    loadAndBuild("data/sample_5000.txt", large, largeOriginal);
    HashTable largeLoaded;
    initTable(largeLoaded, 16);
    bool largeOk = saveIndex(largeOriginal, large, savedLarge) && loadIndex(largeLoaded, large, savedLarge);
    std::vector<std::string> largeQueries = {"graph", "neural network", "the", "quantum", "sort merge quick heap"};
    for (const std::string& q : largeQueries) {
        if (!sameResults(search(q, largeOriginal, (int)large.size()), search(q, largeLoaded, (int)large.size()))) {
            largeOk = false;
        }
    }
    check(largeOk, "save and load on sample_5000 gives identical results on 5 queries");
    freeTable(largeOriginal);
    freeTable(largeLoaded);

    int sizeBefore = loaded.size;
    check(!loadIndex(loaded, small, "tmp_index_missing.txt"), "missing file is rejected");
    writeText(broken, "hello world this is not an index");
    check(!loadIndex(loaded, small, broken), "garbage file is rejected");
    std::string full = readText(saved);
    writeText(broken, full.substr(0, full.size() / 2));
    check(!loadIndex(loaded, small, broken), "file cut off halfway is rejected");
    writeText(broken, full.substr(0, full.size() - 4));
    check(!loadIndex(loaded, small, broken), "file missing its END marker is rejected");
    check(!loadIndex(loaded, large, saved), "index saved for a different number of papers is rejected");
    std::vector<Paper> renamed = small;
    renamed[0].id = "X001";
    check(!loadIndex(loaded, renamed, saved), "index saved for papers with different IDs is rejected");
    std::string header = "SEARCHINDEX 1\n" + std::to_string(n) + " " + std::to_string(papersFingerprint(small)) + " 1\n";
    writeText(broken, header + "graph 1 99 1\nEND\n");
    check(!loadIndex(loaded, small, broken), "posting for a paper that does not exist is rejected");
    check(loaded.size == sizeBefore && search("graph", loaded, n).size() == 3, "table unchanged after rejected loads");

    writeText(broken, header + "graph 1 2 1\nEND\n");
    HashTable crafted;
    initTable(crafted, 16);
    bool craftedOk = loadIndex(crafted, small, broken);
    const std::vector<Posting>* g = lookupTerm(crafted, "graph");
    check(craftedOk && g != nullptr && g->size() == 1 && (*g)[0].paper == 2 && (*g)[0].count == 1,
          "small hand-written index file is accepted");
    freeTable(crafted);

    std::vector<Paper> none;
    HashTable emptyTable;
    HashTable emptyLoaded;
    initTable(emptyTable, 16);
    initTable(emptyLoaded, 16);
    check(saveIndex(emptyTable, none, saved) && loadIndex(emptyLoaded, none, saved) && emptyLoaded.size == 0,
          "empty collection saves and loads");
    freeTable(emptyTable);
    freeTable(emptyLoaded);

    freeTable(original);
    freeTable(loaded);
    std::remove(saved.c_str());
    std::remove(savedLarge.c_str());
    std::remove(broken.c_str());
    return 0;
}