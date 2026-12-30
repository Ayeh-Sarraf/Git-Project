#ifndef LCAFINDER_H
#define LCAFINDER_H

#include <string>
#include "../core/Commit.h"
#include "../datastructures/BST.h"
#include "../datastructures/MyHashMap.h"

using namespace std;
using namespace core;
using namespace datastructures;

namespace algorithms {

class LcaFinder {
public:
    static string find(BST<Commit>& commits, const string& targetHeadId, const string& sourceHeadId) {
        MyHashMap<int> visited;
        string current = targetHeadId;

        while (current != "") {
            visited.put(current, 1);

            Commit* commit = commits.find(current);

            if (commit == nullptr) {
                break;
            }

            current = commit->getParentHash();
        }

        current = sourceHeadId;

        while (current != "") {
            if (visited.contains(current)) {
                return current;
            }

            Commit* commit = commits.find(current);

            if (commit == nullptr) {
                break;
            }

            current = commit->getParentHash();
        }

        return "";
    }
};

}

#endif
