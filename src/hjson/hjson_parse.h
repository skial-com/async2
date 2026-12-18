#ifndef ASYNC2_HJSON_PARSE_H
#define ASYNC2_HJSON_PARSE_H

#include <cstddef>
#include <string>

struct DataNode;

// Where and why a parse failed (the first error found).
struct HjsonError {
    size_t offset = 0;      // byte offset in the input
    int line = 0;           // 1-based
    int column = 0;         // 1-based, in bytes
    std::string message;
};

// Parse HJSON text into a DataNode tree.
// Supports: comments (// and /* */), unquoted keys, unquoted string values,
// multiline strings ('''), trailing commas, optional root braces.
// Returns nullptr on malformed input; then *err, if given, says where and why.
DataNode* HjsonParse(const char* data, size_t len, HjsonError* err = nullptr);

#endif
