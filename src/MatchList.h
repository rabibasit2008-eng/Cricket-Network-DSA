#ifndef MATCHLIST_H
#define MATCHLIST_H
#include <string>

// One real match and the dataset players who played in it. Used only to EXPLAIN
// an edge ("these two are linked because of this match"); the Graph itself stays
// unweighted and knows nothing about matches.
struct Match {
    int id;
    std::string title;
    std::string date;
    std::string venue;
    int* playerIds;   // owned by MatchList
    int playerCount;
    Match* next;
};

// Hand-built singly linked list of matches in file order. Owns every Match.
class MatchList {
    Match* head;
    Match* tail;
    int count;
    MatchList(const MatchList&);              // no copying (raw ownership)
    MatchList& operator=(const MatchList&);
public:
    MatchList();
    ~MatchList();
    // Copies ids[0..n-1]. Returns false if matchId is already in the list.
    bool add(int matchId, const std::string& title, const std::string& date,
             const std::string& venue, const int* ids, int n);
    static bool played(const Match* m, int playerId);
    // First match both players played in, or nullptr. Pass a previous result as
    // `after` to get the next one. O(total players listed over all matches).
    const Match* findShared(int idA, int idB, const Match* after = nullptr) const;
    int size() const;
};

#endif
