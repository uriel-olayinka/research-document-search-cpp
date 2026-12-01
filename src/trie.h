#ifndef TRIE_H
#define TRIE_H

#include <map>
#include <memory>
#include <string>
#include <vector>

class Trie {
public:
    // Adds one normalized word to the prefix tree.
    void insert(const std::string& word);

    // Returns distinct words beginning with the normalized prefix, alphabetically.
    std::vector<std::string> autocomplete(const std::string& prefix) const;

private:
    struct Node {
        bool isWord = false;
        std::map<char, std::unique_ptr<Node>> children;
    };

    static void collect(const Node& node, std::string& word,
                        std::vector<std::string>& results);

    Node root_;
};

#endif
