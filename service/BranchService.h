#ifndef BRANCHSERVICE_H
#define BRANCHSERVICE_H

#include <string>
#include "WorkspaceService.h"
#include "CommitFinder.h"
#include "../storage/IWorkspaceStorage.h"
#include "../storage/IRepositoryStorage.h"
#include "../core/Repository.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/BranchException.h"
#include "../exceptions/MergeException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace datastructures;
using namespace exceptions;

namespace service {

class BranchService {
private:
    Repository& repository;
    IWorkspaceStorage& workspace;
    IRepositoryStorage& storage;
    WorkspaceService& workspaceService;

    string toLowerCase(const string& text) {
        string result = text;

        for (int i = 0; i < (int)result.size(); i++) {
            if (result[i] >= 'A' && result[i] <= 'Z') {
                result[i] = result[i] - 'A' + 'a';
            }
        }

        return result;
    }

    void validateName(const string& name) {
        if (name == "") {
            throw InputException("Branch name cannot be empty");
        }

        for (int i = 0; i < (int)name.size(); i++) {
            char letter = name[i];
            bool isLetter = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z');
            bool isDigit = letter >= '0' && letter <= '9';

            if (!isLetter && !isDigit && letter != '-' && letter != '_') {
                throw BranchException("Invalid branch name: " + name + " (use letters, digits, - and _ only)");
            }
        }
    }

public:
    BranchService(Repository& currentRepository, IWorkspaceStorage& workspaceStorage,
                  IRepositoryStorage& repositoryStorage, WorkspaceService& currentWorkspaceService)
        : repository(currentRepository), workspace(workspaceStorage),
          storage(repositoryStorage), workspaceService(currentWorkspaceService) {
    }

    string createBranch(const string& name) {
        validateName(name);

        if (repository.isDetached()) {
            throw BranchException("Cannot create a branch in detached HEAD state");
        }

        string headId = repository.getHeadCommitId();

        if (headId == "") {
            throw BranchException("No commits yet: make a commit first");
        }

        BranchTree& branchTree = repository.getBranchTree();

        MyArrayList<string> names = repository.getRefTable().keys();

        for (int i = 0; i < names.size(); i++) {
            if (toLowerCase(names.get(i)) == toLowerCase(name)) {
                throw BranchException("Branch already exists: " + names.get(i));
            }
        }

        string parentName = repository.getHeadName();

        branchTree.addBranch(name, parentName, headId);
        repository.indexBranch(name);
        repository.getRefTable().put(name, headId);
        storage.saveBranch(name, headId, parentName, headId);

        return "Created branch " + name;
    }

    string describeBranch(BranchTree::BranchNode* node) {
        string text = node->name;

        if (!repository.isDetached() && node->name == repository.getHeadName()) {
            text = text + " *";
        }

        if (node->forkCommitId != "") {
            text = text + " (fork at " + node->forkCommitId.substr(0, 7) + ")";
        }

        return text;
    }

    void drawChildren(BranchTree::BranchNode* node, const string& prefix, string& text) {
        AVLTree<int> sortedNames;

        for (int i = 0; i < node->children.size(); i++) {
            sortedNames.insert(node->children.get(i)->name, 0);
        }

        MyArrayList<string> names = sortedNames.keys();

        for (int i = 0; i < names.size(); i++) {
            BranchTree::BranchNode* child = repository.getBranchTree().find(names.get(i));
            bool isLast = i == names.size() - 1;

            string connector = "|-- ";
            string nextPrefix = prefix + "|   ";

            if (isLast) {
                connector = "`-- ";
                nextPrefix = prefix + "    ";
            }

            text = text + "\n" + prefix + connector + describeBranch(child);
            drawChildren(child, nextPrefix, text);
        }
    }

    string listBranches() {
        if (repository.getCommits().isEmpty()) {
            throw BranchException("No commits yet: make a commit first");
        }

        BranchTree::BranchNode* root = repository.getBranchTree().find("main");
        string text = "";

        if (repository.isDetached()) {
            text = "(HEAD detached at " + repository.getHeadName().substr(0, 7) + ")\n";
        }

        text = text + describeBranch(root);
        drawChildren(root, "", text);

        return text;
    }

    string checkout(const string& target) {
        if (target == "") {
            throw InputException("Usage: git checkout <branch_name | commit_id>");
        }

        if (repository.getCommits().isEmpty()) {
            throw BranchException("No commits yet: make a commit first");
        }

        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        BranchTree& branchTree = repository.getBranchTree();
        bool isBranch = branchTree.contains(target);
        Commit* targetCommit = nullptr;

        if (isBranch) {
            if (!repository.isDetached() && repository.getHeadName() == target) {
                return "Already on branch '" + target + "'";
            }

            string* id = repository.getRefTable().find(target);

            if (id == nullptr) {
                throw BranchException("Branch has no commits: " + target);
            }

            targetCommit = repository.getCommits().find(*id);
        } else {
            int matches = 0;
            targetCommit = CommitFinder::findOrNull(repository, target, matches);

            if (matches == 0) {
                throw BranchException("Unknown branch or commit: " + target);
            }

            if (matches > 1) {
                throw BranchException("Commit id is ambiguous: " + target);
            }
        }

        if (targetCommit == nullptr) {
            throw BranchException("Commit of " + target + " was not found");
        }

        workspaceService.requireClean();

        Commit* current = repository.getHeadCommit();

        if (current != nullptr) {
            MyArrayList<TrackedFile> currentFiles = current->getFiles().values();

            for (int i = 0; i < currentFiles.size(); i++) {
                workspace.deleteFile(currentFiles.get(i).getPath());
            }
        }

        MyArrayList<TrackedFile> targetFiles = targetCommit->getFiles().values();

        for (int i = 0; i < targetFiles.size(); i++) {
            TrackedFile file = targetFiles.get(i);
            string content = storage.readCommitFile(file.getSourceCommitId(), file.getPath());
            workspace.writeFile(file.getPath(), content);
        }

        if (isBranch) {
            repository.setHead(target, false);
            storage.saveHead(target, false);

            return "Switched to branch '" + target + "'";
        }

        repository.setHead(targetCommit->getId(), true);
        storage.saveHead(targetCommit->getId(), true);

        return "Switched to commit " + targetCommit->getId().substr(0, 7) + " (detached HEAD)";
    }
};

}

#endif
