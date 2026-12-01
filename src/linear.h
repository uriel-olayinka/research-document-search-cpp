// linear.h -- linear-scan TF-IDF search that uses no index (the second algorithm).
#ifndef LINEAR_H
#define LINEAR_H

#include <string>
#include <vector>
#include "common.h"
#include "index.h"

// Scores every paper by scanning its text and returns the matches ranked by TF-IDF.
// Returns exactly the same results as search(), but builds no index.
// Params: query text, papers. Returns: ranked results. Time: Θ(q·T + r log r). Space: Θ(q·r).
std::vector<Result> linearSearch(const std::string& query, const std::vector<Paper>& papers);

#endif