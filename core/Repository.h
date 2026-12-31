#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "Commit.h"
#include "StagingArea.h"
#include "MergeState.h"
#include "../datastructures/BST.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/MyHashMap.h"
#include "../datastructures/MyTrie.h"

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
    MyTrie commitTrie;
    MyTrie branchTrie;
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
        commitTrie.clear();
        branchTrie.clear();
        branchTree.addRoot("main");
        branchTrie.insert("main", "main");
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

    MyTrie& getCommitTrie() {
        return commitTrie;
    }

    MyTrie& getBranchTrie() {
        return branchTrie;
    }

    void addCommit(const Commit& commit) {
        commits.insert(commit.getId(), commit);

        string message = commit.getMessage();
        string word = "";

        for (int i = 0; i <= (int)message.size(); i++) {
            bool isWordLetter = false;

            if (i < (int)message.size()) {
                unsigned char letter = (unsigned char)message[i];
                isWordLetter = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z')
                               || (letter >= '0' && letter <= '9') || letter >= 128;
            }

            if (isWordLetter) {
                word = word + message[i];
            } else {
                commitTrie.insert(word, commit.getId());
                word = "";
            }
        }
    }

    void indexBranch(const string& name) {
        branchTrie.insert(name, name);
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
