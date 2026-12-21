#include "CSVLoader.h"
#include <cctype>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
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

std::string toLower(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i) {
        r[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(r[i])));
    }
    return r;
}

// Excel's "CSV UTF-8" puts EF BB BF at the start of the file.
void stripBom(std::string& line) {
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

// Splits on commas; a field may be "double quoted" (commas inside are kept,
// "" is a literal quote). Returns the field count, or -1 if there are more than
// maxFields fields or a quote is never closed.
int splitCsv(const std::string& line, std::string* out, int maxFields) {
    int count = 0;
    std::string cur;
    bool inQuotes = false;
    bool closedQuote = false;
    for (std::size_t i = 0; i <= line.size(); ++i) {
        // At the end of the line a sentinel comma flushes the last field.
        char c = (i < line.size()) ? line[i] : ',';
        if (inQuotes) {
            if (i == line.size()) {
                return -1;  // unterminated quote
            }
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    ++i;
                } else {
                    inQuotes = false;
                    closedQuote = true;
                }
            } else {
                cur += c;
            }
        } else if (closedQuote) {
            if (c == ',') {
                if (count >= maxFields) {
                    return -1;
                }
                out[count++] = trim(cur);
                cur.clear();
                closedQuote = false;
            } else if (!std::isspace(static_cast<unsigned char>(c))) {
                return -1;  // unexpected characters after closing quote
            }
        } else if (c == '"' && trim(cur).empty()) {
            cur.clear();
            inQuotes = true;
        } else if (c == ',') {
            if (count >= maxFields) {
                return -1;
            }
            out[count++] = trim(cur);
            cur.clear();
        } else {
            cur += c;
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
        if (lineNum == 1) {
            stripBom(line);
        }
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
            if (nFields >= 1 && toLower(fields[0]) == "id") {
                continue;
            }
        }

        if (nFields != 8) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Malformed player row at line " << lineNum
                      << " (expected 8 columns, check quotes/commas)\n";
            continue;
        }

        Record r;
        if (!parseIntStrict(fields[0], r.id) || r.id <= 0) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Invalid player ID at line " << lineNum << "\n";
            continue;
        }
        r.name = fields[1];
        r.country = fields[2];
        r.role = fields[3];
        if (r.name.empty() || r.country.empty() || r.role.empty()) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Empty text field for player ID " << r.id
                      << " at line " << lineNum << "\n";
            continue;
        }
        if (!parseIntStrict(fields[4], r.odiMatches) || r.odiMatches < 0 ||
            !parseIntStrict(fields[5], r.odiRuns) || r.odiRuns < 0 ||
            !parseDoubleStrict(fields[6], r.battingAvg) || !std::isfinite(r.battingAvg) ||
            r.battingAvg < 0.0 ||
            !parseIntStrict(fields[7], r.odiWickets) || r.odiWickets < 0) {
            ++rep.rejectedMalformed;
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

bool loadEdges(const std::string& path, const LinkedList& list, const HashTable* hash,
               Graph& g, LoadReport& rep) {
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
        if (lineNum == 1) {
            stripBom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }

        std::string fields[3];
        int nFields = splitCsv(line, fields, 3);
        if (!checkedHeader) {
            checkedHeader = true;
            // A header row (a,b / source,target / ...) has no numeric ID in it.
            int ignored = 0;
            if (nFields >= 2 && !parseIntStrict(fields[0], ignored) &&
                !parseIntStrict(fields[1], ignored)) {
                continue;
            }
        }

        if (nFields != 2 && nFields != 3) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Malformed edge row at line " << lineNum
                      << " (expected 2 columns, or 3 with a weight)\n";
            continue;
        }

        int idA = 0;
        int idB = 0;
        if (!parseIntStrict(fields[0], idA) || !parseIntStrict(fields[1], idB)) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Invalid edge ID at line " << lineNum << "\n";
            continue;
        }

        Node* na = (hash != nullptr) ? hash->find(idA) : list.findById(idA);
        Node* nb = (hash != nullptr) ? hash->find(idB) : list.findById(idB);
        if (na == nullptr || nb == nullptr) {
            ++rep.rejectedUnknownId;
            std::cerr << "[CSVLoader] Rejected edge (" << idA << ", " << idB
                      << ") at line " << lineNum << ": unknown player ID\n";
            continue;
        }

        if (idA == idB) {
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

bool loadEdges(const std::string& path, const LinkedList& list, Graph& g, LoadReport& rep) {
    return loadEdges(path, list, nullptr, g, rep);
}

bool loadMatches(const std::string& path, const HashTable& hash, MatchList& matches,
                 LoadReport& rep) {
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[CSVLoader] Error: cannot open matches file: " << path << "\n";
        return false;
    }

    std::string line;
    int lineNum = 0;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        ++lineNum;
        if (lineNum == 1) {
            stripBom(line);
        }
        if (trim(line).empty()) {
            continue;
        }

        std::string fields[5];
        int nFields = splitCsv(line, fields, 5);  // also trims a trailing '\r'
        if (!checkedHeader) {
            checkedHeader = true;
            if (nFields >= 1 && toLower(fields[0]) == "match_id") {
                continue;
            }
        }

        int matchId = 0;
        if (nFields != 5 || !parseIntStrict(fields[0], matchId) || matchId <= 0 ||
            fields[1].empty()) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Malformed match row at line " << lineNum << "\n";
            continue;
        }

        // First pass counts the IDs so the array can be sized exactly.
        std::string token;
        int n = 0;
        std::istringstream counter(fields[4]);
        while (counter >> token) {
            ++n;
        }
        int* ids = new int[n];
        bool numbersOk = (n >= 2);
        bool playersOk = true;
        std::istringstream reader(fields[4]);
        for (int i = 0; i < n && numbersOk && playersOk; ++i) {
            reader >> token;
            numbersOk = parseIntStrict(token, ids[i]);
            playersOk = !numbersOk || hash.find(ids[i]) != nullptr;
        }

        if (!numbersOk) {
            ++rep.rejectedMalformed;
            std::cerr << "[CSVLoader] Invalid player list for match " << matchId
                      << " at line " << lineNum << "\n";
        } else if (!playersOk) {
            ++rep.rejectedUnknownId;
            std::cerr << "[CSVLoader] Rejected match " << matchId << " at line " << lineNum
                      << ": unknown player ID " << token << "\n";
        } else if (!matches.add(matchId, fields[1], fields[2], fields[3], ids, n)) {
            ++rep.rejectedDuplicateId;
            std::cerr << "[CSVLoader] Rejected duplicate match ID " << matchId
                      << " at line " << lineNum << "\n";
        } else {
            ++rep.loaded;
        }
        delete[] ids;
    }
    return true;
}
