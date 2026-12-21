#include "check.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"
#include "../src/Graph.h"
#include "../src/CSVLoader.h"

namespace {

void testEmptyFixture() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/empty/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 0);
    CHECK(pRep.rejectedDuplicateId == 0);
    CHECK(list.size() == 0);

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/empty/edges.csv", list, g, eRep));
    CHECK(eRep.loaded == 0);
}

void testSingleFixture() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/single/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 1);
    CHECK(list.size() == 1);
    CHECK(hash.find(1) == list.findById(1));

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/single/edges.csv", list, g, eRep));
    CHECK(eRep.loaded == 0);
}

void testTriangleFixture() {
    LinkedList list;
    HashTable hash(11);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/triangle/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 3);

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/triangle/edges.csv", list, g, eRep));
    CHECK(eRep.loaded == 3);

    int order[3];
    CHECK(g.bfs(0, order) == 3);
    CHECK(g.dfs(0, order) == 3);
}

void testBadRecordsFixture() {
    // Without hash (nullptr -> list scan fallback)
    LinkedList listNoHash;
    LoadReport repNoHash;
    CHECK(loadPlayers("data/fixtures/bad_records/players.csv", listNoHash, nullptr, repNoHash));
    CHECK(repNoHash.loaded == 2);
    CHECK(repNoHash.rejectedDuplicateId == 1);

    // With hash
    LinkedList list;
    HashTable hash(11);
    LoadReport rep;
    CHECK(loadPlayers("data/fixtures/bad_records/players.csv", list, &hash, rep));
    CHECK(rep.loaded == 2);
    CHECK(rep.rejectedDuplicateId == 1);
    CHECK(list.findById(1)->rec.name == "Test Player A");
}

void testBadEdgesFixture() {
    LinkedList list;
    HashTable hash(11);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/bad_edges/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 3);

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/bad_edges/edges.csv", list, g, eRep));
    CHECK(eRep.loaded == 1);
    CHECK(eRep.rejectedUnknownId == 1);
    CHECK(eRep.rejectedSelfLoop == 1);
    CHECK(eRep.skippedRepeatedEdge == 1);
    CHECK(g.hasEdge(0, 1));
}

// Plan T4: loading the real records file gives the expected record count.
void testRealDatasetCounts() {
    LinkedList list;
    HashTable hash(79);
    LoadReport pRep;
    CHECK(loadPlayers("data/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 60);
    CHECK(pRep.totalRejected() == 0);
    CHECK(list.size() == 60);
    CHECK(list.first()->rec.id == 1);   // file order is kept

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/edges.csv", list, &hash, g, eRep));
    CHECK(eRep.loaded == 429);
    CHECK(eRep.totalRejected() == 0);
}

void testMalformedBomAndQuotedCsv() {
    const char* pPath = "tmp_loader_players.csv";
    const char* ePath = "tmp_loader_edges.csv";
    {
        std::ofstream pf(pPath, std::ios::binary);
        // UTF-8 BOM + CRLF + quoted comma + escaped quotes + multiple malformed rows
        pf << "\xEF\xBB\xBFid,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets\r\n"
           << "1,\"Azam, Babar\",Pakistan,Batter,142,6446,52.41,0\r\n"
           << "2,\"Player \"\"Two\"\"\",India,Bowler,50,100,12.5,60\r\n"
           << "0,Zero Id,India,Batter,10,10,10.0,0\r\n"
           << "3,,India,Batter,10,10,10.0,0\r\n"
           << "4,Bad Num,India,Batter,10,10,nan,0\r\n"
           << "5,\"Unterminated,India,Batter,10,10,10.0,0\r\n"
           << "6,Too,Many,Cols,India,Batter,10,10,10.0,0\r\n";
    }
    {
        std::ofstream ef(ePath, std::ios::binary);
        ef << "source_id,target_id,weight\r\n"
           << "1,2,8\r\n"
           << "1,bad\r\n"
           << "1\r\n";
    }

    LinkedList list;
    HashTable hash(11);
    LoadReport pRep;
    CHECK(loadPlayers(pPath, list, &hash, pRep));
    CHECK(pRep.loaded == 2);
    CHECK(pRep.rejectedMalformed == 5);
    CHECK(list.findById(1)->rec.name == "Azam, Babar");
    CHECK(list.findById(2)->rec.name == "Player \"Two\"");

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges(ePath, list, &hash, g, eRep));
    CHECK(eRep.loaded == 1);
    CHECK(eRep.rejectedMalformed == 2);
    CHECK(g.hasEdge(0, 1));

    std::remove(pPath);
    std::remove(ePath);
}

// matches.csv rows: good ones load, bad ones are rejected whole, and findShared
// returns every match two players have in common, in file order.
void testMatchesLoadAndFindShared() {
    LinkedList list;
    HashTable hash(7);
    for (int id = 1; id <= 4; ++id) {
        hash.insert(list.insertTail(Record{id, "P", "X", "Batter", 1, 1, 1.0, 0}));
    }
    const char* path = "tmp_loader_matches.csv";
    {
        std::ofstream mf(path, std::ios::binary);
        mf << "match_id,title,date,venue,player_ids\r\n"
           << "1,First,1 Jan 2020,Lahore,1 2 3\r\n"
           << "2,\"Second, final\",2 Jan 2020,Delhi,1 2\r\n"
           << "2,Repeated ID,3 Jan 2020,Delhi,1 3\r\n"   // duplicate match ID
           << "3,Unknown player,3 Jan 2020,Delhi,1 99\r\n"
           << "4,Bad list,3 Jan 2020,Delhi,1 x\r\n"
           << "5,One player,3 Jan 2020,Delhi,1\r\n"
           << "6,Too few columns\r\n";
    }
    MatchList matches;
    LoadReport rep;
    CHECK(loadMatches(path, hash, matches, rep));
    std::remove(path);
    CHECK(rep.loaded == 2 && matches.size() == 2);
    CHECK(rep.rejectedDuplicateId == 1);
    CHECK(rep.rejectedUnknownId == 1);
    CHECK(rep.rejectedMalformed == 3);

    const Match* m = matches.findShared(1, 2);
    CHECK(m != nullptr && m->title == "First" && m->venue == "Lahore");
    m = matches.findShared(2, 1, m);                      // order of players is irrelevant
    CHECK(m != nullptr && m->title == "Second, final");
    CHECK(matches.findShared(1, 2, m) == nullptr);        // no third one
    CHECK(matches.findShared(1, 4) == nullptr);           // 4 played in nothing
    CHECK(!loadMatches("no_such_file.csv", hash, matches, rep));
}

}  // namespace

int main() {
    testEmptyFixture();
    testSingleFixture();
    testTriangleFixture();
    testBadRecordsFixture();
    testBadEdgesFixture();
    testRealDatasetCounts();
    testMalformedBomAndQuotedCsv();
    testMatchesLoadAndFindShared();
    std::cout << "test_loader: 8/8 tests passed\n";
    return 0;
}
