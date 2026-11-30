#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include "index.h"

// Returns milliseconds between two time points
double msBetween(std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

// Times building, saving, and loading the index for one data file and saves the averages to a CSV file
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./time_saveload <data file> [output csv]\n";
        return 1;
    }
    std::string dataFile = argv[1];
    std::string csvFile = "results/saveload.csv";
    if (argc >= 3) {
        csvFile = argv[2];
    }
    std::vector<Paper> papers;
    int badLines = 0;
    if (!loadPapers(dataFile, papers, badLines)) {
        std::cerr << "Error: could not open " << dataFile << "\n";
        return 1;
    }

    const int repeats = 3;
    const std::string tmp = "tmp_index_timing.idx";

    HashTable table;
    double buildMs = 0.0;
    for (int r = 0; r < repeats; r++) {
        auto start = std::chrono::steady_clock::now();
        initTable(table, 16);
        buildIndex(papers, table);
        auto end = std::chrono::steady_clock::now();
        buildMs += msBetween(start, end);
        if (r < repeats - 1) {
            freeTable(table);
        }
    }
    buildMs /= repeats;

    bool ok = true;
    double saveMs = 0.0;
    for (int r = 0; r < repeats; r++) {
        auto start = std::chrono::steady_clock::now();
        ok = saveIndex(table, papers, tmp) && ok;
        auto end = std::chrono::steady_clock::now();
        saveMs += msBetween(start, end);
    }
    saveMs /= repeats;

    std::ifstream f(tmp, std::ios::binary | std::ios::ate);
    double fileKb = f ? (double)f.tellg() / 1024.0 : -1.0;
    f.close();

    double loadMs = 0.0;
    bool sameSize = true;
    for (int r = 0; r < repeats; r++) {
        HashTable loaded;
        initTable(loaded, 16);
        auto start = std::chrono::steady_clock::now();
        ok = loadIndex(loaded, papers, tmp) && ok;
        auto end = std::chrono::steady_clock::now();
        loadMs += msBetween(start, end);
        if (loaded.size != table.size) {
            sameSize = false;
        }
        freeTable(loaded);
    }
    loadMs /= repeats;

    std::cout << std::fixed << std::setprecision(2)
              << "Papers: " << papers.size() << "  Words: " << table.size << "  Repeats: " << repeats << "\n"
              << "Build index:  " << buildMs << " ms\n"
              << "Save index:   " << saveMs << " ms\n"
              << "Load index:   " << loadMs << " ms\n"
              << "Index file:   " << fileKb << " KB\n"
              << "All saves and loads succeeded: " << (ok && sameSize ? "yes" : "NO") << "\n";

    std::ofstream csv(csvFile);
    if (csv) {
        csv << "papers,words,build_ms,save_ms,load_ms,file_kb,ok\n"
            << papers.size() << "," << table.size << "," << buildMs << "," << saveMs << ","
            << loadMs << "," << fileKb << "," << (ok && sameSize ? "yes" : "no") << "\n";
        std::cout << "Saved results to " << csvFile << "\n";
    } else {
        std::cerr << "Error: could not write " << csvFile << "\n";
    }

    freeTable(table);
    std::remove(tmp.c_str());
    return ok && sameSize ? 0 : 1;
}