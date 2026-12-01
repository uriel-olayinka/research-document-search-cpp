#include "trie.h"

#include "common.h"

void Trie::insert(const std::string& word) {
    const std::vector<std::string> normalized = tokenize(word);
    if (normalized.size() != 1) {
        return;
    }

    Node* current = &root_;
    for (char ch : normalized.front()) {
        auto& child = current->children[ch];
        if (!child) {
            child = std::make_unique<Node>();
        }
        current = child.get();
    }
    current->isWord = true;
}

void Trie::collect(const Node& node, std::string& word,
                   std::vector<std::string>& results) {
    if (node.isWord) {
        results.push_back(word);
    }
    for (const auto& child : node.children) {
        word.push_back(child.first);
        collect(*child.second, word, results);
        word.pop_back();
    }
}

std::vector<std::string> Trie::autocomplete(const std::string& prefix) const {
    const std::vector<std::string> normalized = tokenize(prefix);
    if (normalized.size() != 1) {
        return {};
    }

    const std::string& cleanPrefix = normalized.front();
    const Node* current = &root_;
    for (char ch : cleanPrefix) {
        const auto child = current->children.find(ch);
        if (child == current->children.end()) {
            return {};
        }
        current = child->second.get();
    }

    std::vector<std::string> results;
    std::string word = cleanPrefix;
    collect(*current, word, results);
    return results;
}
