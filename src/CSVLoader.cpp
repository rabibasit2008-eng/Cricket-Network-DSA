#include "CSVLoader.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

int splitCsv(const std::string& line, std::string* out, int maxFields) {
    int count = 0;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= line.size(); ++i) {
        if (i == line.size() || line[i] == ',') {
            if (count >= maxFields) {
                return -1;
            }
            out[count++] = trim(line.substr(start, i - start));
            start = i + 1;
        }
    }
    return count;
}

bool parseIntStrict(const std::string& s, int& val) {
    if (s.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        int parsed = std::stoi(s, &pos);
        if (pos != s.size()) {
            return false;
        }
        val = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseDoubleStrict(const std::string& s, double& val) {
    if (s.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        double parsed = std::stod(s, &pos);
        if (pos != s.size()) {
            return false;
        }
        val = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

bool loadPlayers(const std::string& path, LinkedList& list, HashTable* hash, LoadReport& rep) {
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[CSVLoader] Error: cannot open players file: " << path << "\n";
        return false;
    }

    std::string line;
    int lineNum = 0;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        ++lineNum;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }

        std::string fields[8];
        int nFields = splitCsv(line, fields, 8);
        if (!checkedHeader) {
            checkedHeader = true;
            if (nFields >= 1 && fields[0] == "id") {
                continue;
            }
        }

        if (nFields != 8) {
            std::cerr << "[CSVLoader] Malformed player row at line " << lineNum
                      << " (expected 8 columns)\n";
            continue;
        }

        Record r;
        if (!parseIntStrict(fields[0], r.id) || r.id <= 0) {
            std::cerr << "[CSVLoader] Invalid player ID at line " << lineNum << "\n";
            continue;
        }
        r.name = fields[1];
        r.country = fields[2];
        r.role = fields[3];
        if (!parseIntStrict(fields[4], r.odiMatches) || r.odiMatches < 0 ||
            !parseIntStrict(fields[5], r.odiRuns) || r.odiRuns < 0 ||
            !parseDoubleStrict(fields[6], r.battingAvg) || r.battingAvg < 0.0 ||
            !parseIntStrict(fields[7], r.odiWickets) || r.odiWickets < 0) {
            std::cerr << "[CSVLoader] Invalid numeric field for player ID " << r.id
                      << " at line " << lineNum << "\n";
            continue;
        }

        bool duplicate = (hash != nullptr)
                             ? (hash->find(r.id) != nullptr)
                             : (list.findById(r.id) != nullptr);
        if (duplicate) {
            ++rep.rejectedDuplicateId;
            std::cerr << "[CSVLoader] Rejected duplicate player ID " << r.id
                      << " (" << r.name << ") at line " << lineNum << "\n";
            continue;
        }

        Node* node = list.insertTail(r);
        if (hash != nullptr) {
            hash->insert(node);
        }
        ++rep.loaded;
    }
    return true;
}

bool loadEdges(const std::string& path, const LinkedList& list, Graph& g, LoadReport& rep) {
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[CSVLoader] Error: cannot open edges file: " << path << "\n";
        return false;
    }

    std::string line;
    int lineNum = 0;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        ++lineNum;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }

        std::string fields[2];
        int nFields = splitCsv(line, fields, 2);
        if (!checkedHeader) {
            checkedHeader = true;
            if (nFields == 2 && fields[0] == "a" && fields[1] == "b") {
                continue;
            }
        }

        if (nFields != 2) {
            std::cerr << "[CSVLoader] Malformed edge row at line " << lineNum
                      << " (expected 2 columns)\n";
            continue;
        }

        int idA = 0;
        int idB = 0;
        if (!parseIntStrict(fields[0], idA) || !parseIntStrict(fields[1], idB)) {
            std::cerr << "[CSVLoader] Invalid edge ID at line " << lineNum << "\n";
            continue;
        }

        Node* na = list.findById(idA);
        Node* nb = list.findById(idB);
        if (na == nullptr || nb == nullptr) {
            ++rep.rejectedUnknownId;
            std::cerr << "[CSVLoader] Rejected edge (" << idA << ", " << idB
                      << ") at line " << lineNum << ": unknown player ID\n";
            continue;
        }

        if (idA == idB || na->index == nb->index) {
            ++rep.rejectedSelfLoop;
            std::cerr << "[CSVLoader] Rejected self-loop (" << idA << ", " << idB
                      << ") at line " << lineNum << "\n";
            continue;
        }

        if (!g.addEdge(na->index, nb->index)) {
            ++rep.skippedRepeatedEdge;
            std::cerr << "[CSVLoader] Skipped repeated edge (" << idA << ", " << idB
                      << ") at line " << lineNum << "\n";
            continue;
        }

        ++rep.loaded;
    }
    return true;
}
