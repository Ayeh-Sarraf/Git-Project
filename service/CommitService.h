#ifndef COMMITSERVICE_H
#define COMMITSERVICE_H

#include <string>
#include <chrono>
#include "../storage/IRepositoryStorage.h"
#include "../core/Repository.h"
#include "../core/Config.h"
#include "../core/ChangeType.h"
#include "../algorithms/Hasher.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/CommitException.h"
#include "../exceptions/MergeException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace algorithms;
using namespace datastructures;
using namespace exceptions;

namespace service {

class CommitService {
private:
    Repository& repository;
    IRepositoryStorage& storage;

    long long currentTimeMillis() {
        auto now = chrono::system_clock::now().time_since_epoch();
        return chrono::duration_cast<chrono::milliseconds>(now).count();
    }

    string createCommit(const string& message, bool allowEmpty) {
        if (message == "") {
            throw InputException("Commit message cannot be empty");
        }

        if (repository.isDetached()) {
            throw CommitException("Cannot commit in detached HEAD state");
        }

        StagingArea& staging = repository.getStaging();

        if (staging.isEmpty() && !allowEmpty) {
            throw CommitException("Nothing to commit: staging area is empty");
        }

        Config config = storage.loadConfig();

        if (!config.hasUser()) {
            throw CommitException("Author is not registered. Run: git register <name> <email>");
        }

        string author = config.getName() + " <" + config.getEmail() + ">";
        string parentId = repository.getHeadCommitId();
        Commit* parent = repository.getHeadCommit();

        AVLTree<string> finalHashes;

        if (parent != nullptr) {
            MyArrayList<TrackedFile> parentFiles = parent->getFiles().values();

            for (int i = 0; i < parentFiles.size(); i++) {
                finalHashes.insert(parentFiles.get(i).getPath(), parentFiles.get(i).getHash());
            }
        }

        MyArrayList<StagedEntry> entries = staging.getEntries();

        for (int i = 0; i < entries.size(); i++) {
            StagedEntry entry = entries.get(i);

            if (entry.getChangeType() == DELETED) {
                finalHashes.remove(entry.getPath());
            } else {
                finalHashes.insert(entry.getPath(), entry.getHash());
            }
        }

        MyArrayList<string> paths = finalHashes.keys();
        MyArrayList<string> hashes = finalHashes.values();
        long long time = currentTimeMillis();
        string id = Hasher::hashCommit(parentId, paths, hashes, author, time, message);

        Commit newCommit(parentId, author, time, message);
        newCommit.setId(id);

        for (int i = 0; i < paths.size(); i++) {
            string path = paths.get(i);

            if (staging.contains(path)) {
                newCommit.addFile(TrackedFile(path, hashes.get(i), id));
            } else {
                newCommit.addFile(*parent->findFile(path));
            }
        }

        for (int i = 0; i < entries.size(); i++) {
            if (entries.get(i).getChangeType() != DELETED) {
                storage.copyStagedFileToCommit(id, entries.get(i).getPath());
            }
        }

        storage.saveCommit(newCommit);

        repository.getCommits().insert(id, newCommit);

        string branchName = repository.getHeadName();
        BranchTree& branchTree = repository.getBranchTree();

        branchTree.addCommit(branchName, id);
        repository.getRefTable().put(branchName, id);

        BranchTree::BranchNode* node = branchTree.find(branchName);
        storage.saveBranch(branchName, id, node->parentName, node->forkCommitId);

        staging.clear();
        storage.clearStaging();

        return "[" + branchName + " " + id.substr(0, 7) + "] " + message;
    }
public:
    CommitService(Repository& currentRepository, IRepositoryStorage& repositoryStorage)
        : repository(currentRepository), storage(repositoryStorage) {
    }

    string commit(const string& message) {
        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        return createCommit(message, false);
    }

    string commitMerge(const string& message) {
        return createCommit(message, true);
    }
};

}

#endif
