// The straightforward version: correct, readable, and it allocates for every field.
#pragma once

#include <exception>
#include <istream>
#include <map>
#include <string>
#include <vector>

#include "record.hpp"

inline std::vector<std::string> split(const std::string& line, char sep) {
    std::vector<std::string> fields;
    std::string field;
    for (char c : line) {
        if (c == sep) {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

inline Report analyze_naive(std::istream& in) {
    std::map<std::string, Stats> by_path;
    Report report;
    std::string line;
    while (std::getline(in, line)) {
        const auto fields = split(line, ' ');
        if (fields.size() != 6) {
            ++report.skipped;
            continue;
        }
        try {
            const auto status = std::stoul(fields[3]);
            const auto bytes = std::stoull(fields[4]);
            const auto latency = std::stoull(fields[5]);
            by_path[fields[2]].add(static_cast<unsigned>(status), bytes, latency);
        } catch (const std::exception&) {  // stoul reports bad numbers by throwing
            ++report.skipped;
        }
    }
    for (const auto& [path, stats] : by_path) report.rows.push_back({path, stats});
    sort_rows(report.rows);
    return report;
}
