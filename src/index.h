// index.h -- hand-written hash table used as an inverted index, TF-IDF ranked search,
// merge sort of results, and saving/loading the index.
// Complexity variables: N = papers, T = total words, V = distinct words,
// q = distinct query words, P = total posting-list length of the query words, r = matching papers.
#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>
#include "common.h"

constexpr double kMaxLoadFactor = 0.75;        // resize when size / buckets exceeds this
constexpr unsigned long kHashSeed = 5381;      // djb2 starting value
constexpr unsigned long kHashMultiplier = 33;  // djb2 multiplier
constexpr int kDefaultBuckets = 16;            // starting bucket count for temporary tables

// One paper that contains a word, and how many times it appears there
struct Posting {
    int paper;
    int count;
};

// One word in the table: its posting list and the next entry in the same bucket's chain
struct TermEntry {
    std::string word;
    std::vector<Posting> postings;
    TermEntry* next;
};

// Hash table with chaining: an array of bucket chains, the bucket count, and the number of words
struct HashTable {
    TermEntry** buckets;
    int bucketCount;
    int size;
};

// One search result: the paper's position in the papers vector and its TF-IDF score
struct Result {
    int paper;
    double score;
};

// Turns a word into a large number used to pick its bucket (djb2 hash).
// Params: word. Returns: the hash value. Time: Θ(word length).
unsigned long hashWord(const std::string& word);

// Sets up an empty table.
// Params: table to set up, number of buckets. Time: Θ(bucketCount).
void initTable(HashTable& table, int bucketCount);

// Adds one occurrence of a word in a paper, creating or updating its posting list.
// Params: table, word, paper position. Time: Θ(1) average (amortized over resizes), Θ(V) worst.
void insertTerm(HashTable& table, const std::string& word, int paper);

// Finds a word's posting list.
// Params: table, word. Returns: pointer to the posting list, or nullptr if absent. Time: Θ(1) average, Θ(V) worst.
const std::vector<Posting>* lookupTerm(const HashTable& table, const std::string& word);

// Doubles the number of buckets and moves every entry to its new bucket.
// Params: table. Time: Θ(V + bucketCount).
void resizeTable(HashTable& table);

// Frees every entry and the bucket array.
// Params: table. Time: Θ(V + bucketCount).
void freeTable(HashTable& table);

// Splits every paper's title and abstract into words and adds each word to the table.
// Params: papers, table to fill. Time: Θ(T) average, Θ(T·V) worst. Space: Θ(V + T).
void buildIndex(const std::vector<Paper>& papers, HashTable& table);

// Computes a word's inverse document frequency.
// Params: table, word, N. Returns: ln(N / df), or 0 if the word is not in the table. Time: Θ(1) average.
double computeIDF(const HashTable& table, const std::string& word, int totalPapers);

// Adds up the TF-IDF score of every paper containing at least one query word (repeated words count once).
// Params: table, query words, N. Returns: matching papers in paper order. Time: Θ(N + P + q²). Space: Θ(N).
std::vector<Result> scorePapers(const HashTable& table, const std::vector<std::string>& words, int totalPapers);

// Sorts results by score, highest first; equal scores keep their original order (stable merge sort).
// Params: results to sort in place. Time: Θ(r log r). Space: Θ(r).
void mergeSortResults(std::vector<Result>& results);

// Tokenizes the query, scores matching papers, and ranks them.
// Params: query text, table, N. Returns: ranked results. Time: Θ(N + P + r log r).
std::vector<Result> search(const std::string& query, const HashTable& table, int totalPapers);

// Returns only papers containing every distinct query term, ranked by their combined TF-IDF score.
// Params: query text, table, N. Returns: ranked matches, or empty if the query is empty or a term is absent.
// Time: O(mq + P_first * q * log N + r log r), where m is query tokens and P_first is the first term's posting count.
// Space: O(q + r), where q is the number of distinct query terms and r is the number of matches.
std::vector<Result> searchAnd(const std::string& query, const HashTable& table, int totalPapers);

// Computes a number identifying the loaded papers, used to check that a saved index matches them.
// Params: papers. Returns: djb2-style hash of all paper IDs. Time: O(total ID length).
unsigned long papersFingerprint(const std::vector<Paper>& papers);

// Writes the index to a text file.
// Params: table, papers it was built from, file path. Returns: false if the file cannot be written. Time: Θ(V + T).
bool saveIndex(const HashTable& table, const std::vector<Paper>& papers, const std::string& filename);

// Reads a saved index; rejects missing, corrupted, or mismatched files and leaves the table unchanged.
// Params: table to replace, currently loaded papers, file path. Returns: true if loaded. Time: Θ(V + T).
bool loadIndex(HashTable& table, const std::vector<Paper>& papers, const std::string& filename);

#endif
