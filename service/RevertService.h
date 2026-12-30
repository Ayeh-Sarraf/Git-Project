#ifndef REVERTSERVICE_H
#define REVERTSERVICE_H

#include <string>
#include "WorkspaceService.h"
#include "CommitService.h"
#include "CommitFinder.h"
#include "../storage/IWorkspaceStorage.h"
#include "../storage/IRepositoryStorage.h"
#include "../core/Repository.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/CommitException.h"
#include "../exceptions/MergeException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace datastructures;
using namespace exceptions;

namespace service {

class RevertService {
private:
    Repository& repository;
    IWorkspaceStorage& workspace;
    IRepositoryStorage& storage;
    WorkspaceService& workspaceService;
    CommitService& commitService;

    bool isInHistory(const string& commitId) {
        Commit* current = repository.getHeadCommit();

        while (current != nullptr) {
            if (current->getId() == commitId) {
                return true;
            }

            if (!current->hasParent()) {
                break;
            }

            current = repository.getCommits().find(current->getParentHash());
        }

        return false;
    }

public:
    RevertService(Repository& currentRepository, IWorkspaceStorage& workspaceStorage,
                  IRepositoryStorage& repositoryStorage, WorkspaceService& currentWorkspaceService,
                  CommitService& currentCommitService)
        : repository(currentRepository), workspace(workspaceStorage), storage(repositoryStorage),
          workspaceService(currentWorkspaceService), commitService(currentCommitService) {
    }

    string revert(const string& idText) {
        Commit* target = CommitFinder::find(repository, idText);

        if (repository.isDetached()) {
            throw CommitException("Cannot revert in detached HEAD state");
        }

        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        if (!isInHistory(target->getId())) {
            throw CommitException("Commit is not in the history of the current branch: " + idText);
        }

        if (!storage.loadConfig().hasUser()) {
            throw CommitException("Author is not registered. Run: git register <name> <email>");
        }

        workspaceService.requireClean();

        Commit* head = repository.getHeadCommit();
        Commit* parent = nullptr;

        if (target->hasParent()) {
            parent = repository.getCommits().find(target->getParentHash());
        }

        AVLTree<int> restoreSet;
        AVLTree<int> deleteSet;

        MyArrayList<TrackedFile> targetFiles = target->getFiles().values();

        for (int i = 0; i < targetFiles.size(); i++) {
            TrackedFile file = targetFiles.get(i);
            TrackedFile* parentFile = nullptr;

            if (parent != nullptr) {
                parentFile = parent->findFile(file.getPath());
            }

            if (parentFile != nullptr && parentFile->getHash() == file.getHash()) {
                continue;
            }

            TrackedFile* headFile = head->findFile(file.getPath());

            if (headFile == nullptr || headFile->getHash() != file.getHash()) {
                throw CommitException("Cannot revert: " + file.getPath() + " was changed after this commit");
            }

            if (parentFile == nullptr) {
                deleteSet.insert(file.getPath(), 0);
            } else {
                restoreSet.insert(file.getPath(), 0);
            }
        }

        if (parent != nullptr) {
            MyArrayList<TrackedFile> parentFiles = parent->getFiles().values();

            for (int i = 0; i < parentFiles.size(); i++) {
                TrackedFile file = parentFiles.get(i);

                if (target->findFile(file.getPath()) != nullptr) {
                    continue;
                }

                if (head->findFile(file.getPath()) != nullptr) {
                    throw CommitException("Cannot revert: " + file.getPath() + " was created again after this commit");
                }

                restoreSet.insert(file.getPath(), 0);
            }
        }

        MyArrayList<string> deletePaths = deleteSet.keys();

        for (int i = 0; i < deletePaths.size(); i++) {
            workspace.deleteFile(deletePaths.get(i));
            workspaceService.stageDeletion(deletePaths.get(i));
        }

        MyArrayList<string> restorePaths = restoreSet.keys();

        for (int i = 0; i < restorePaths.size(); i++) {
            string path = restorePaths.get(i);
            TrackedFile* parentFile = parent->findFile(path);
            string content = storage.readCommitFile(parentFile->getSourceCommitId(), path);

            workspace.writeFile(path, content);
            workspaceService.stageContent(path, content);
        }

        return commitService.commit("Revert \"" + target->getMessage() + "\"");
    }
};

}

#endif
