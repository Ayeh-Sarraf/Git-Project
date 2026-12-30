#ifndef WORKSPACESERVICE_H
#define WORKSPACESERVICE_H

#include <string>
#include "../storage/IWorkspaceStorage.h"
#include "../storage/IRepositoryStorage.h"
#include "../core/Repository.h"
#include "../core/ChangeType.h"
#include "../core/MergeState.h"
#include "../algorithms/Hasher.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/WorkspaceException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace algorithms;
using namespace datastructures;
using namespace exceptions;

namespace service {

class WorkspaceService {
private:
    Repository& repository;
    IWorkspaceStorage& workspace;
    IRepositoryStorage& storage;

    bool pathMatches(const string& filePath, const string& target) {
        if (target == ".") {
            return true;
        }

        if (filePath == target) {
            return true;
        }

        return filePath.rfind(target + "/", 0) == 0;
    }

    AVLTree<string> buildTrackedFiles() {
        AVLTree<string> tracked;
        Commit* last = repository.getHeadCommit();

        if (last != nullptr) {
            MyArrayList<TrackedFile> files = last->getFiles().values();

            for (int i = 0; i < files.size(); i++) {
                tracked.insert(files.get(i).getPath(), files.get(i).getHash());
            }
        }

        MyArrayList<StagedEntry> entries = repository.getStaging().getEntries();

        for (int i = 0; i < entries.size(); i++) {
            StagedEntry entry = entries.get(i);

            if (entry.getChangeType() == DELETED) {
                tracked.remove(entry.getPath());
            } else {
                tracked.insert(entry.getPath(), entry.getHash());
            }
        }

        return tracked;
    }

    void addSection(string& text, const string& title, MyArrayList<string>& lines) {
        if (lines.isEmpty()) {
            return;
        }

        if (text != "") {
            text = text + "\n";
        }

        text = text + title + ":";

        for (int i = 0; i < lines.size(); i++) {
            text = text + "\n  " + lines.get(i);
        }
    }

    void collectStatus(MyArrayList<string>& stagedLines, MyArrayList<string>& modified,
                       MyArrayList<string>& deleted, MyArrayList<string>& untracked) {
        AVLTree<string> tracked = buildTrackedFiles();
        MyArrayList<string> workFiles = workspace.listFiles();
        AVLTree<string> workHashes;

        for (int i = 0; i < workFiles.size(); i++) {
            string path = workFiles.get(i);
            workHashes.insert(path, Hasher::hashBlob(workspace.readFile(path)));
        }

        MyArrayList<StagedEntry> entries = repository.getStaging().getEntries();

        for (int i = 0; i < entries.size(); i++) {
            StagedEntry entry = entries.get(i);
            string label = "modified";

            if (entry.getChangeType() == ADDED) {
                label = "new";
            } else if (entry.getChangeType() == DELETED) {
                label = "deleted";
            }

            stagedLines.add(label + ": " + entry.getPath());
        }

        MyArrayList<string> workPaths = workHashes.keys();

        for (int i = 0; i < workPaths.size(); i++) {
            string path = workPaths.get(i);
            string* trackedHash = tracked.find(path);

            if (trackedHash == nullptr) {
                untracked.add(path);
            } else if (*trackedHash != *workHashes.find(path)) {
                modified.add(path);
            }
        }

        MyArrayList<string> trackedPaths = tracked.keys();

        for (int i = 0; i < trackedPaths.size(); i++) {
            if (!workHashes.contains(trackedPaths.get(i))) {
                deleted.add(trackedPaths.get(i));
            }
        }
    }

public:
    string normalizePath(const string& input) {
        string path = "";

        for (int i = 0; i < (int)input.size(); i++) {
            if (input[i] == '\\') {
                path = path + '/';
            } else {
                path = path + input[i];
            }
        }

        while (path.size() >= 2 && path.substr(0, 2) == "./") {
            path = path.substr(2);
        }

        while (path.size() > 1 && path.back() == '/') {
            path.pop_back();
        }

        if (path == "") {
            throw InputException("Path cannot be empty");
        }

        if (path == ".") {
            return path;
        }

        if (path[0] == '/' || path.find(':') != string::npos) {
            throw InputException("Path must be inside the project folder");
        }

        bool jumpsOut = path == ".." || path.rfind("../", 0) == 0;

        if (path.find("/../") != string::npos) {
            jumpsOut = true;
        }

        if (path.size() >= 3 && path.substr(path.size() - 3) == "/..") {
            jumpsOut = true;
        }

        if (jumpsOut) {
            throw InputException("Path must be inside the project folder");
        }

        return path;
    }

    WorkspaceService(Repository& currentRepository, IWorkspaceStorage& workspaceStorage, IRepositoryStorage& repositoryStorage)
        : repository(currentRepository), workspace(workspaceStorage), storage(repositoryStorage) {
    }

    void stageContent(const string& path, const string& content) {
        StagingArea& staging = repository.getStaging();
        Commit* last = repository.getHeadCommit();
        string hash = Hasher::hashBlob(content);

        TrackedFile* lastFile = nullptr;

        if (last != nullptr) {
            lastFile = last->findFile(path);
        }

        if (lastFile != nullptr && lastFile->getHash() == hash) {
            staging.remove(path);
            storage.deleteStagedFile(path);
        } else {
            string changeType = ADDED;

            if (lastFile != nullptr) {
                changeType = MODIFIED;
            }

            staging.put(path, changeType, hash);
            storage.writeStagedFile(path, content);
        }

        storage.saveStaging(staging);
    }

    void stageDeletion(const string& path) {
        StagingArea& staging = repository.getStaging();
        Commit* last = repository.getHeadCommit();

        if (last != nullptr && last->findFile(path) != nullptr) {
            staging.put(path, DELETED, "");
        } else {
            staging.remove(path);
        }

        storage.deleteStagedFile(path);
        storage.saveStaging(staging);
    }

    string add(const string& pathText) {
        string target = normalizePath(pathText);
        StagingArea& staging = repository.getStaging();
        Commit* last = repository.getHeadCommit();

        MyArrayList<string> workFiles = workspace.listFiles();
        AVLTree<int> workSet;

        for (int i = 0; i < workFiles.size(); i++) {
            workSet.insert(workFiles.get(i), 0);
        }

        int matched = 0;
        int changes = 0;
        MyArrayList<string> workPaths = workSet.keys();

        for (int i = 0; i < workPaths.size(); i++) {
            string path = workPaths.get(i);

            if (!pathMatches(path, target)) {
                continue;
            }

            matched++;

            string content = workspace.readFile(path);
            string hash = Hasher::hashBlob(content);

            TrackedFile* lastFile = nullptr;

            if (last != nullptr) {
                lastFile = last->findFile(path);
            }

            if (lastFile != nullptr && lastFile->getHash() == hash) {
                if (staging.remove(path)) {
                    storage.deleteStagedFile(path);
                    changes++;
                }

                continue;
            }

            string changeType = ADDED;

            if (lastFile != nullptr) {
                changeType = MODIFIED;
            }

            staging.put(path, changeType, hash);
            storage.writeStagedFile(path, content);
            changes++;
        }

        AVLTree<int> candidateSet;

        if (last != nullptr) {
            MyArrayList<TrackedFile> files = last->getFiles().values();

            for (int i = 0; i < files.size(); i++) {
                candidateSet.insert(files.get(i).getPath(), 0);
            }
        }

        MyArrayList<string> stagedPaths = staging.getPaths();

        for (int i = 0; i < stagedPaths.size(); i++) {
            candidateSet.insert(stagedPaths.get(i), 0);
        }

        MyArrayList<string> candidates = candidateSet.keys();

        for (int i = 0; i < candidates.size(); i++) {
            string path = candidates.get(i);

            if (!pathMatches(path, target) || workSet.contains(path)) {
                continue;
            }

            matched++;

            TrackedFile* lastFile = nullptr;

            if (last != nullptr) {
                lastFile = last->findFile(path);
            }

            if (lastFile != nullptr) {
                StagedEntry* entry = staging.find(path);

                if (entry != nullptr && entry->getChangeType() == DELETED) {
                    continue;
                }

                staging.put(path, DELETED, "");
                storage.deleteStagedFile(path);
                changes++;
            } else {
                if (staging.remove(path)) {
                    storage.deleteStagedFile(path);
                    changes++;
                }
            }
        }

        if (matched == 0) {
            throw WorkspaceException("No files match: " + pathText);
        }

        storage.saveStaging(staging);

        if (changes == 0) {
            return "Nothing new to stage";
        }

        return "Staged " + to_string(changes) + " change(s)";
    }

    string removeFile(const string& pathText) {
        string path = normalizePath(pathText);

        if (path == ".") {
            throw InputException("Usage: git rm <file_path>");
        }

        AVLTree<string> tracked = buildTrackedFiles();

        if (!tracked.contains(path)) {
            throw WorkspaceException("File is not tracked: " + pathText);
        }

        StagingArea& staging = repository.getStaging();
        Commit* last = repository.getHeadCommit();

        if (workspace.fileExists(path)) {
            workspace.deleteFile(path);
        }

        if (last != nullptr && last->findFile(path) != nullptr) {
            staging.put(path, DELETED, "");
        } else {
            staging.remove(path);
        }

        storage.deleteStagedFile(path);
        storage.saveStaging(staging);

        return "Removed " + path;
    }

    string restoreFile(const string& pathText, bool stagedOnly) {
        string path = normalizePath(pathText);

        if (path == ".") {
            throw InputException("Usage: git restore [--staged] <file_path>");
        }

        StagingArea& staging = repository.getStaging();
        StagedEntry* entry = staging.find(path);

        if (stagedOnly) {
            if (entry == nullptr) {
                throw WorkspaceException("File is not staged: " + pathText);
            }

            staging.remove(path);
            storage.deleteStagedFile(path);
            storage.saveStaging(staging);

            return "Unstaged " + path;
        }

        string content = "";

        if (entry != nullptr && entry->getChangeType() == DELETED) {
            throw WorkspaceException("File is staged for deletion. Run: git restore --staged " + pathText);
        }

        if (entry != nullptr) {
            content = storage.readStagedFile(path);
        } else {
            Commit* last = repository.getHeadCommit();
            TrackedFile* lastFile = nullptr;

            if (last != nullptr) {
                lastFile = last->findFile(path);
            }

            if (lastFile == nullptr) {
                throw WorkspaceException("File is not tracked: " + pathText);
            }

            content = storage.readCommitFile(lastFile->getSourceCommitId(), path);
        }

        workspace.writeFile(path, content);

        return "Restored " + path;
    }

    string listTrackedFiles() {
        AVLTree<string> tracked = buildTrackedFiles();
        MyArrayList<string> paths = tracked.keys();

        if (paths.isEmpty()) {
            return "No tracked files";
        }

        string text = "";

        for (int i = 0; i < paths.size(); i++) {
            if (i > 0) {
                text = text + "\n";
            }

            text = text + paths.get(i);
        }

        return text;
    }

    string status() {
        string text = "";

        if (repository.isDetached()) {
            text = "HEAD detached at " + repository.getHeadName().substr(0, 7);
        } else {
            text = "On branch " + repository.getHeadName();
        }

        MyArrayList<string> stagedLines;
        MyArrayList<string> modified;
        MyArrayList<string> deleted;
        MyArrayList<string> untracked;

        collectStatus(stagedLines, modified, deleted, untracked);

        MergeState& mergeState = repository.getMergeState();

        if (mergeState.isActive()) {
            text = text + "\nMerge in progress: branch '" + mergeState.getSourceBranch() + "'";
            MyArrayList<string> conflicts = mergeState.getConflicts();
            addSection(text, "Unresolved conflicts", conflicts);
        } else if (stagedLines.isEmpty() && modified.isEmpty() && deleted.isEmpty() && untracked.isEmpty()) {
            return text + "\nNothing to commit, working area clean";
        }

        addSection(text, "Staged", stagedLines);
        addSection(text, "Modified", modified);
        addSection(text, "Deleted", deleted);
        addSection(text, "Untracked", untracked);

        return text;
    }

    void requireClean() {
        MyArrayList<string> stagedLines;
        MyArrayList<string> modified;
        MyArrayList<string> deleted;
        MyArrayList<string> untracked;

        collectStatus(stagedLines, modified, deleted, untracked);

        if (stagedLines.isEmpty() && modified.isEmpty() && deleted.isEmpty() && untracked.isEmpty()) {
            return;
        }

        string message = "Working area is not clean: ";
        message = message + to_string(stagedLines.size()) + " staged, ";
        message = message + to_string(modified.size()) + " modified, ";
        message = message + to_string(deleted.size()) + " deleted, ";
        message = message + to_string(untracked.size()) + " untracked. ";
        message = message + "Commit or discard them first";

        throw WorkspaceException(message);
    }
};

}

#endif
