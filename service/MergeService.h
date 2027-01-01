#ifndef MERGESERVICE_H
#define MERGESERVICE_H

#include <string>
#include "WorkspaceService.h"
#include "CommitService.h"
#include "../storage/IWorkspaceStorage.h"
#include "../storage/IRepositoryStorage.h"
#include "../core/Repository.h"
#include "../core/MergeState.h"
#include "../algorithms/LcaFinder.h"
#include "../algorithms/DiffEngine.h"
#include "../algorithms/Hasher.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/BranchException.h"
#include "../exceptions/CommitException.h"
#include "../exceptions/MergeException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace algorithms;
using namespace datastructures;
using namespace exceptions;

namespace service {

class MergeService {
private:
    Repository& repository;
    IWorkspaceStorage& workspace;
    IRepositoryStorage& storage;
    WorkspaceService& workspaceService;
    CommitService& commitService;

    string mergeMessage(const string& source, const string& target) {
        return "Merge branch '" + source + "' into '" + target + "'";
    }

    bool hasMarker(const string& content, const string& marker) {
        if (content.rfind(marker, 0) == 0) {
            return true;
        }

        return content.find("\n" + marker) != string::npos;
    }

    bool hasConflictMarkers(const string& content) {
        return hasMarker(content, "<<<<<<<") || hasMarker(content, "=======") || hasMarker(content, ">>>>>>>");
    }

    string readVersion(TrackedFile* file) {
        if (file == nullptr) {
            return "";
        }

        return storage.readCommitFile(file->getSourceCommitId(), file->getPath());
    }

    void applySource(TrackedFile& sourceFile) {
        string content = readVersion(&sourceFile);
        workspace.writeFile(sourceFile.getPath(), content);
        workspaceService.stageContent(sourceFile.getPath(), content);
    }

    void applyDeletion(const string& path) {
        if (workspace.fileExists(path)) {
            workspace.deleteFile(path);
        }

        workspaceService.stageDeletion(path);
    }

    bool hasPathClash(Commit* base, Commit* source, Commit* target) {
        AVLTree<int> finalPaths;
        MyArrayList<TrackedFile> targetFiles = target->getFiles().values();

        for (int i = 0; i < targetFiles.size(); i++) {
            string path = targetFiles.get(i).getPath();
            TrackedFile* baseFile = base->findFile(path);

            bool willBeDeleted = baseFile != nullptr && source->findFile(path) == nullptr
                                 && baseFile->getHash() == targetFiles.get(i).getHash();

            if (!willBeDeleted) {
                finalPaths.insert(path, 0);
            }
        }

        MyArrayList<TrackedFile> sourceFiles = source->getFiles().values();

        for (int i = 0; i < sourceFiles.size(); i++) {
            string path = sourceFiles.get(i).getPath();
            TrackedFile* baseFile = base->findFile(path);

            if (baseFile == nullptr || baseFile->getHash() != sourceFiles.get(i).getHash()) {
                finalPaths.insert(path, 0);
            }
        }

        MyArrayList<string> paths = finalPaths.keys();

        for (int i = 0; i < paths.size(); i++) {
            string path = paths.get(i);

            for (int j = 0; j < (int)path.size(); j++) {
                if (path[j] == '/' && finalPaths.contains(path.substr(0, j))) {
                    return true;
                }
            }
        }

        return false;
    }

public:
    MergeService(Repository& currentRepository, IWorkspaceStorage& workspaceStorage,
                 IRepositoryStorage& repositoryStorage, WorkspaceService& currentWorkspaceService,
                 CommitService& currentCommitService)
        : repository(currentRepository), workspace(workspaceStorage), storage(repositoryStorage),
          workspaceService(currentWorkspaceService), commitService(currentCommitService) {
    }

    string merge(const string& sourceName) {
        if (sourceName == "") {
            throw InputException("Usage: git merge <source_branch>");
        }

        if (repository.getCommits().isEmpty()) {
            throw BranchException("No commits yet: make a commit first");
        }

        if (repository.isDetached()) {
            throw MergeException("Cannot merge in detached HEAD state");
        }

        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        if (!repository.getBranchTree().contains(sourceName)) {
            throw BranchException("Branch not found: " + sourceName);
        }

        string targetName = repository.getHeadName();

        if (sourceName == targetName) {
            throw MergeException("Cannot merge a branch into itself");
        }

        if (!storage.loadConfig().hasUser()) {
            throw CommitException("Author is not registered. Run: git register <name> <email>");
        }

        workspaceService.requireClean();

        string targetHeadId = repository.getHeadCommitId();
        string* sourceHeadPointer = repository.getRefTable().find(sourceName);

        if (sourceHeadPointer == nullptr) {
            throw BranchException("Branch has no commits: " + sourceName);
        }

        string sourceHeadId = *sourceHeadPointer;
        string baseId = LcaFinder::find(repository.getCommits(), targetHeadId, sourceHeadId);

        if (baseId == "") {
            throw MergeException("No common ancestor found");
        }

        if (baseId == sourceHeadId) {
            return "Already up to date";
        }

        Commit* base = repository.getCommits().find(baseId);
        Commit* source = repository.getCommits().find(sourceHeadId);
        Commit* target = repository.getCommits().find(targetHeadId);

        if (hasPathClash(base, source, target)) {
            throw MergeException("Cannot merge: a path is a file in one branch and a folder in the other");
        }

        AVLTree<int> conflictSet;

        MyArrayList<TrackedFile> baseFiles = base->getFiles().values();

        for (int i = 0; i < baseFiles.size(); i++) {
            TrackedFile baseFile = baseFiles.get(i);
            string path = baseFile.getPath();

            if (source->findFile(path) != nullptr) {
                continue;
            }

            TrackedFile* targetFile = target->findFile(path);

            if (targetFile == nullptr) {
                continue;
            }

            if (targetFile->getHash() == baseFile.getHash()) {
                applyDeletion(path);
            } else {
                conflictSet.insert(path, 0);
            }
        }

        MyArrayList<TrackedFile> sourceFiles = source->getFiles().values();

        for (int i = 0; i < sourceFiles.size(); i++) {
            TrackedFile sourceFile = sourceFiles.get(i);
            string path = sourceFile.getPath();
            TrackedFile* baseFile = base->findFile(path);
            TrackedFile* targetFile = target->findFile(path);

            if (baseFile == nullptr) {
                if (targetFile == nullptr) {
                    applySource(sourceFile);
                } else if (targetFile->getHash() != sourceFile.getHash()) {
                    conflictSet.insert(path, 0);
                }
            } else if (baseFile->getHash() != sourceFile.getHash()) {
                if (targetFile != nullptr && targetFile->getHash() == baseFile->getHash()) {
                    applySource(sourceFile);
                } else if (targetFile == nullptr || targetFile->getHash() != sourceFile.getHash()) {
                    conflictSet.insert(path, 0);
                }
            }
        }

        MyArrayList<string> conflicts = conflictSet.keys();

        if (conflicts.isEmpty()) {
            if (repository.getStaging().isEmpty()) {
                return "Already up to date";
            }

            return commitService.commitMerge(mergeMessage(sourceName, targetName));
        }

        MergeState& state = repository.getMergeState();
        state.start(sourceName, baseId, sourceHeadId);

        string text = "";

        for (int i = 0; i < conflicts.size(); i++) {
            string path = conflicts.get(i);
            string ours = readVersion(target->findFile(path));
            string theirs = readVersion(source->findFile(path));

            workspace.writeFile(path, DiffEngine::conflictText(ours, theirs));
            state.addConflict(path);
            text = text + "CONFLICT: " + path + "\n";
        }

        storage.saveMergeState(state);

        return text + "Merge stopped; resolve conflicts with \"git conflict resolve\"";
    }

    string resolveConflict(const string& pathText, const string& option) {
        MergeState& state = repository.getMergeState();

        if (!state.isActive()) {
            throw MergeException("No merge in progress");
        }

        string path = workspaceService.normalizePath(pathText);

        if (!state.hasConflict(path)) {
            throw MergeException("File is not in conflict: " + pathText);
        }

        if (option != "ours" && option != "theirs" && option != "manual") {
            throw InputException("Option must be ours, theirs or manual");
        }

        Commit* head = repository.getHeadCommit();
        Commit* source = repository.getCommits().find(state.getSourceCommitId());
        TrackedFile* headFile = head->findFile(path);
        TrackedFile* sourceFile = source->findFile(path);

        if (option == "ours") {
            if (headFile != nullptr) {
                string content = readVersion(headFile);
                workspace.writeFile(path, content);
                workspaceService.stageContent(path, content);
            } else {
                if (workspace.fileExists(path)) {
                    workspace.deleteFile(path);
                }

                workspaceService.stageDeletion(path);
            }
        } else if (option == "theirs") {
            if (sourceFile != nullptr) {
                string content = readVersion(sourceFile);
                workspace.writeFile(path, content);
                workspaceService.stageContent(path, content);
            } else {
                if (workspace.fileExists(path)) {
                    workspace.deleteFile(path);
                }

                workspaceService.stageDeletion(path);
            }
        } else {
            if (workspace.fileExists(path)) {
                string content = workspace.readFile(path);

                if (hasConflictMarkers(content)) {
                    throw MergeException("Conflict markers are still in " + pathText);
                }

                workspaceService.stageContent(path, content);
            } else {
                workspaceService.stageDeletion(path);
            }
        }

        state.removeConflict(path);

        string text = "Resolved " + path;

        if (state.getConflictCount() > 0) {
            storage.saveMergeState(state);
            return text + " (" + to_string(state.getConflictCount()) + " conflict(s) left)";
        }

        string result = commitService.commitMerge(mergeMessage(state.getSourceBranch(), repository.getHeadName()));

        state.clear();
        storage.clearMergeState();

        return text + "\n" + result;
    }

    string abortMerge() {
        MergeState& state = repository.getMergeState();

        if (!state.isActive()) {
            throw MergeException("No merge in progress");
        }

        Commit* head = repository.getHeadCommit();

        AVLTree<int> mergePaths;
        MyArrayList<string> stagedPaths = repository.getStaging().getPaths();

        for (int i = 0; i < stagedPaths.size(); i++) {
            mergePaths.insert(stagedPaths.get(i), 0);
        }

        MyArrayList<string> conflicts = state.getConflicts();

        for (int i = 0; i < conflicts.size(); i++) {
            mergePaths.insert(conflicts.get(i), 0);
        }

        repository.getStaging().clear();
        storage.clearStaging();

        Commit* source = repository.getCommits().find(state.getSourceCommitId());
        MyArrayList<string> paths = mergePaths.keys();

        for (int i = 0; i < paths.size(); i++) {
            string path = paths.get(i);
            bool cameFromSource = source->findFile(path) != nullptr;

            if (head->findFile(path) == nullptr && cameFromSource && workspace.fileExists(path)) {
                workspace.deleteFile(path);
            }
        }

        for (int i = 0; i < paths.size(); i++) {
            string path = paths.get(i);
            TrackedFile* headFile = head->findFile(path);

            if (headFile != nullptr) {
                workspace.writeFile(path, readVersion(headFile));
            }
        }

        MyArrayList<TrackedFile> headFiles = head->getFiles().values();

        for (int i = 0; i < headFiles.size(); i++) {
            TrackedFile file = headFiles.get(i);

            if (!workspace.fileExists(file.getPath())) {
                workspace.writeFile(file.getPath(), readVersion(&file));
            } else if (Hasher::hashBlob(workspace.readFile(file.getPath())) != file.getHash()) {
                workspace.writeFile(file.getPath(), readVersion(&file));
            }
        }

        state.clear();
        storage.clearMergeState();

        return "Merge aborted";
    }
};

}

#endif
