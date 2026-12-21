#include "MatchList.h"

MatchList::MatchList() : head(nullptr), tail(nullptr), count(0) {}

MatchList::~MatchList() {
    while (head != nullptr) {
        Match* next = head->next;
        delete[] head->playerIds;
        delete head;
        head = next;
    }
}

bool MatchList::add(int matchId, const std::string& title, const std::string& date,
                    const std::string& venue, const int* ids, int n) {
    for (const Match* m = head; m != nullptr; m = m->next) {
        if (m->id == matchId) {
            return false;
        }
    }
    int* copy = new int[n];
    for (int i = 0; i < n; ++i) {
        copy[i] = ids[i];
    }
    Match* m = new Match{matchId, title, date, venue, copy, n, nullptr};
    if (tail == nullptr) {
        head = m;
    } else {
        tail->next = m;
    }
    tail = m;
    ++count;
    return true;
}

bool MatchList::played(const Match* m, int playerId) {
    for (int i = 0; i < m->playerCount; ++i) {
        if (m->playerIds[i] == playerId) {
            return true;
        }
    }
    return false;
}

const Match* MatchList::findShared(int idA, int idB, const Match* after) const {
    for (const Match* m = (after == nullptr) ? head : after->next; m != nullptr; m = m->next) {
        if (played(m, idA) && played(m, idB)) {
            return m;
        }
    }
    return nullptr;
}

int MatchList::size() const {
    return count;
}
