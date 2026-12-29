#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "Commit.h"
#include "StagingArea.h"
#include "MergeState.h"
#include "../datastructures/BST.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/MyHashMap.h"

using namespace std;
using namespace datastructures;

namespace core {

class Repository {
private:
    BST<Commit> commits;
    BranchTree branchTree;
    MyHashMap<string> refTable;
    StagingArea staging;
    MergeState mergeState;
    string headName;
    bool detached;

public:
    Repository() {
        reset();
    }

    void reset() {
        commits.clear();
        branchTree.clear();
        refTable.clear();
        staging.clear();
        mergeState.clear();
        branchTree.addRoot("main");
        headName = "main";
        detached = false;
    }

    BST<Commit>& getCommits() {
        return commits;
    }

    BranchTree& getBranchTree() {
        return branchTree;
    }

    MyHashMap<string>& getRefTable() {
        return refTable;
    }

    StagingArea& getStaging() {
        return staging;
    }

    MergeState& getMergeState() {
        return mergeState;
    }

    string getHeadName() const {
        return headName;
    }

    bool isDetached() const {
        return detached;
    }

    void setHead(const string& name, bool isDetachedHead) {
        headName = name;
        detached = isDetachedHead;
    }

    string getHeadCommitId() {
        if (detached) {
            return headName;
        }

        string* id = refTable.find(headName);

        if (id == nullptr) {
            return "";
        }

        return *id;
    }

    Commit* getHeadCommit() {
        string id = getHeadCommitId();

        if (id == "") {
            return nullptr;
        }

        return commits.find(id);
    }
};

}

#endif
