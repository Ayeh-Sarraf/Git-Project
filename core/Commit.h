#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include "TrackedFile.h"
#include "../datastructures/AVLTree.h"

using namespace std;
using namespace datastructures;

namespace core {

    class Commit {
    private:
        string id;
        string parentHash;
        string author;
        string message;
        long long timestamp;
        AVLTree<TrackedFile> files;

    public:
        Commit() {
            timestamp = 0;
        }

        Commit(const string& parentHash, const string& author, long long timestamp, const string& message) {
            this->id = "";
            this->parentHash = parentHash;
            this->author = author;
            this->timestamp = timestamp;
            this->message = message;
        }

        string getId() const {
            return id;
        }

        void setId(const string& newId) {
            id = newId;
        }

        string getParentHash() const {
            return parentHash;
        }

        string getAuthor() const {
            return author;
        }

        string getMessage() const {
            return message;
        }

        long long getTimestamp() const {
            return timestamp;
        }

        bool hasParent() const {
            return parentHash != "";
        }

        void addFile(const TrackedFile& file) {
            files.insert(file.getPath(), file);
        }

        TrackedFile* findFile(const string& path) {
            return files.find(path);
        }

        AVLTree<TrackedFile>& getFiles() {
            return files;
        }

        int getFileCount() const {
            return files.size();
        }
    };

}

#endif