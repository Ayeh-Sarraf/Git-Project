#ifndef MERGESTATE_H
#define MERGESTATE_H

#include <string>
#include "../datastructures/MyArrayList.h"

using namespace std;
using namespace datastructures;

namespace core {

class MergeState {
private:
    bool active;
    string sourceBranch;
    string baseCommitId;
    string sourceCommitId;
    MyArrayList<string> conflicts;

public:
    MergeState() {
        active = false;
    }

    void start(const string& source, const string& baseId, const string& sourceId) {
        active = true;
        sourceBranch = source;
        baseCommitId = baseId;
        sourceCommitId = sourceId;
        conflicts.clear();
    }

    void clear() {
        active = false;
        sourceBranch = "";
        baseCommitId = "";
        sourceCommitId = "";
        conflicts.clear();
    }

    bool isActive() const {
        return active;
    }

    string getSourceBranch() const {
        return sourceBranch;
    }

    string getBaseCommitId() const {
        return baseCommitId;
    }

    string getSourceCommitId() const {
        return sourceCommitId;
    }

    MyArrayList<string> getConflicts() const {
        return conflicts;
    }

    int getConflictCount() const {
        return conflicts.size();
    }

    void addConflict(const string& path) {
        conflicts.add(path);
    }

    bool hasConflict(const string& path) const {
        for (int i = 0; i < conflicts.size(); i++) {
            if (conflicts.get(i) == path) {
                return true;
            }
        }

        return false;
    }

    void removeConflict(const string& path) {
        for (int i = 0; i < conflicts.size(); i++) {
            if (conflicts.get(i) == path) {
                conflicts.removeAt(i);
                return;
            }
        }
    }
};

}

#endif
