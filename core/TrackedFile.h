#ifndef TRACKEDFILE_H
#define TRACKEDFILE_H

#include <string>

using namespace std;

namespace core {

    class TrackedFile {
    private:
        string path;
        string hash;
        string sourceCommitId;

    public:
        TrackedFile() {
        }

        TrackedFile(const string& path, const string& hash, const string& sourceCommitId) {
            this->path = path;
            this->hash = hash;
            this->sourceCommitId = sourceCommitId;
        }

        string getPath() const {
            return path;
        }

        string getHash() const {
            return hash;
        }

        string getSourceCommitId() const {
            return sourceCommitId;
        }

        void setSourceCommitId(const string& id) {
            sourceCommitId = id;
        }
    };

}

#endif