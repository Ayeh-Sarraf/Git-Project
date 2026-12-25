#ifndef STAGINGAREA_H
#define STAGINGAREA_H

#include <string>
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"

using namespace std;
using namespace datastructures;

namespace core {

    class StagedEntry {
    private:
        string path;
        string changeType;
        string hash;

    public:
        StagedEntry() {
        }

        StagedEntry(const string& path, const string& changeType, const string& hash) {
            this->path = path;
            this->changeType = changeType;
            this->hash = hash;
        }

        string getPath() const {
            return path;
        }

        string getChangeType() const {
            return changeType;
        }

        string getHash() const {
            return hash;
        }
    };

    class StagingArea {
    private:
        AVLTree<StagedEntry> entries;

    public:
        void put(const string& path, const string& changeType, const string& hash) {
            entries.insert(path, StagedEntry(path, changeType, hash));
        }

        bool remove(const string& path) {
            return entries.remove(path);
        }

        StagedEntry* find(const string& path) {
            return entries.find(path);
        }

        bool contains(const string& path) {
            return entries.contains(path);
        }

        MyArrayList<string> getPaths() const {
            return entries.keys();
        }

        MyArrayList<StagedEntry> getEntries() const {
            return entries.values();
        }

        int size() const {
            return entries.size();
        }

        bool isEmpty() const {
            return entries.isEmpty();
        }

        void clear() {
            entries.clear();
        }
    };

}

#endif