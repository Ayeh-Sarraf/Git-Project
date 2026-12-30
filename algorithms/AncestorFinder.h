#ifndef ANCESTORFINDER_H
#define ANCESTORFINDER_H

#include <string>
#include "../core/Commit.h"
#include "../datastructures/BST.h"

using namespace std;
using namespace core;
using namespace datastructures;

namespace algorithms {

class AncestorFinder {
public:
    static bool isAncestor(BST<Commit>& commits, const string& ancestorId, const string& descendantId) {
        string current = descendantId;

        while (current != "") {
            if (current == ancestorId) {
                return true;
            }

            Commit* commit = commits.find(current);

            if (commit == nullptr) {
                return false;
            }

            current = commit->getParentHash();
        }

        return false;
    }
};

}

#endif
