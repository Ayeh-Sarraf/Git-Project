#ifndef REMOTESERVICE_H
#define REMOTESERVICE_H

#include <string>
#include "WorkspaceService.h"
#include "../storage/IRepositoryStorage.h"
#include "../storage/IWorkspaceStorage.h"
#include "../storage/IRemoteStorage.h"
#include "../core/Repository.h"
#include "../core/Config.h"
#include "../algorithms/AncestorFinder.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/BranchException.h"
#include "../exceptions/MergeException.h"
#include "../exceptions/RemoteException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace algorithms;
using namespace datastructures;
using namespace exceptions;

namespace service {

class RemoteService {
private:
    Repository& repository;
    IRepositoryStorage& storage;
    IWorkspaceStorage& workspace;
    IRemoteStorage& remoteStorage;
    WorkspaceService& workspaceService;

    string getRemotePath() {
        string path = storage.loadConfig().getRemotePath();

        if (path == "") {
            throw RemoteException("No remote registered. Run: git remote <path>");
        }

        return path;
    }

    void loadExistingRemote(const string& path, Repository& remote) {
        if (!remoteStorage.isRepository(path)) {
            throw RemoteException("Remote repository not found: " + path);
        }

        remoteStorage.loadRemote(path, remote);
    }

    void writeCommitFiles(Commit* commit) {
        MyArrayList<TrackedFile> files = commit->getFiles().values();

        for (int i = 0; i < files.size(); i++) {
            TrackedFile file = files.get(i);
            workspace.writeFile(file.getPath(), storage.readCommitFile(file.getSourceCommitId(), file.getPath()));
        }
    }

public:
    RemoteService(Repository& currentRepository, IRepositoryStorage& repositoryStorage,
                  IWorkspaceStorage& workspaceStorage, IRemoteStorage& currentRemoteStorage,
                  WorkspaceService& currentWorkspaceService)
        : repository(currentRepository), storage(repositoryStorage), workspace(workspaceStorage),
          remoteStorage(currentRemoteStorage), workspaceService(currentWorkspaceService) {
    }

    string setRemote(const string& pathText) {
        string path = remoteStorage.resolvePath(pathText);

        if (!remoteStorage.isRepository(path) && !remoteStorage.isUsableFolder(path)) {
            throw RemoteException("Folder exists but is not empty and is not a repository: " + path);
        }

        Config config = storage.loadConfig();
        config.setRemotePath(path);
        storage.saveConfig(config);

        return "Remote set to " + path;
    }

    string cloneRepository(const string& remoteText, const string& localText) {
        string remotePath = remoteStorage.resolvePath(remoteText);
        string localPath = remoteStorage.resolvePath(localText);

        if (!remoteStorage.isRepository(remotePath)) {
            throw RemoteException("Remote repository not found: " + remotePath);
        }

        if (!remoteStorage.isUsableFolder(localPath)) {
            throw RemoteException("Destination must not exist or must be empty: " + localPath);
        }

        Repository remote;
        remoteStorage.loadRemote(remotePath, remote);

        if (remote.getRefTable().find("main") == nullptr) {
            throw RemoteException("The remote has no commits on branch main");
        }

        remoteStorage.cloneInto(remotePath, localPath);

        storage.switchRoot(localPath);
        repository.reset();
        storage.loadRepository(repository);

        Commit* head = repository.getHeadCommit();

        if (head != nullptr) {
            writeCommitFiles(head);
        }

        return "Cloned into " + localPath;
    }

    string push(const string& branchName) {
        if (branchName == "") {
            throw InputException("Usage: git push <branch_name>");
        }

        if (repository.getCommits().isEmpty()) {
            throw RemoteException("No commits yet: make a commit first");
        }

        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        string remotePath = getRemotePath();
        BranchTree::BranchNode* node = repository.getBranchTree().find(branchName);
        string* localHeadPointer = repository.getRefTable().find(branchName);

        if (node == nullptr || localHeadPointer == nullptr) {
            throw BranchException("Branch not found or has no commits: " + branchName);
        }

        string localHead = *localHeadPointer;

        if (!remoteStorage.isRepository(remotePath)) {
            if (!remoteStorage.isUsableFolder(remotePath)) {
                throw RemoteException("Remote folder is not empty and is not a repository: " + remotePath);
            }

            remoteStorage.createRemote(remotePath);
        }

        Repository remote;
        remoteStorage.loadRemote(remotePath, remote);

        string* remoteHeadPointer = remote.getRefTable().find(branchName);

        if (remoteHeadPointer != nullptr) {
            string remoteHead = *remoteHeadPointer;

            if (remoteHead == localHead) {
                return "Everything up to date";
            }

            if (!AncestorFinder::isAncestor(repository.getCommits(), remoteHead, localHead)) {
                throw RemoteException("Push rejected: the remote has commits that are not in your history. Pull first");
            }
        }

        if (node->parentName != "") {
            string* parentHead = remote.getRefTable().find(node->parentName);

            if (parentHead == nullptr || !AncestorFinder::isAncestor(repository.getCommits(), node->forkCommitId, *parentHead)) {
                throw RemoteException("Make sure parent branch '" + node->parentName + "' is up to date on the remote first");
            }
        }

        MyArrayList<string> ids;
        string current = localHead;

        while (current != "" && !remote.getCommits().contains(current)) {
            Commit* commit = repository.getCommits().find(current);

            if (commit == nullptr) {
                throw RemoteException("Local history is corrupted: missing commit " + current);
            }

            ids.add(current);
            current = commit->getParentHash();
        }

        for (int i = ids.size() - 1; i >= 0; i--) {
            remoteStorage.copyCommitToRemote(remotePath, ids.get(i));
        }

        remoteStorage.saveRemoteBranch(remotePath, branchName, localHead, node->parentName, node->forkCommitId);

        return "Pushed " + to_string(ids.size()) + " commit(s) to '" + branchName + "'";
    }

    string pull(const string& branchName) {
        if (branchName == "") {
            throw InputException("Usage: git pull <branch_name>");
        }

        if (repository.getMergeState().isActive()) {
            throw MergeException("Merge in progress: resolve the conflicts first");
        }

        string remotePath = getRemotePath();
        Repository remote;
        loadExistingRemote(remotePath, remote);

        workspaceService.requireClean();

        string* remoteHeadPointer = remote.getRefTable().find(branchName);
        BranchTree::BranchNode* remoteNode = remote.getBranchTree().find(branchName);

        if (remoteHeadPointer == nullptr || remoteNode == nullptr) {
            throw BranchException("Branch not found on the remote: " + branchName);
        }

        string remoteHead = *remoteHeadPointer;
        BranchTree& tree = repository.getBranchTree();
        BranchTree::BranchNode* localNode = tree.find(branchName);
        string localHead = "";
        string* localHeadPointer = repository.getRefTable().find(branchName);

        if (localHeadPointer != nullptr) {
            localHead = *localHeadPointer;
        }

        if (localHead != "") {
            if (localHead == remoteHead) {
                return "Already up to date";
            }

            if (!AncestorFinder::isAncestor(remote.getCommits(), localHead, remoteHead)) {
                throw RemoteException("Pull rejected: you have local commits that are not on the remote. Push first");
            }
        }

        if (localNode == nullptr) {
            string* parentHead = repository.getRefTable().find(remoteNode->parentName);

            if (parentHead == nullptr || !AncestorFinder::isAncestor(repository.getCommits(), remoteNode->forkCommitId, *parentHead)) {
                throw RemoteException("Pull the parent branch '" + remoteNode->parentName + "' first");
            }
        }

        MyArrayList<string> newIds;
        string current = remoteHead;

        while (current != "" && !repository.getCommits().contains(current)) {
            Commit* remoteCommit = remote.getCommits().find(current);

            if (remoteCommit == nullptr) {
                throw RemoteException("Remote history is corrupted: missing commit " + current);
            }

            newIds.add(current);
            current = remoteCommit->getParentHash();
        }

        for (int i = newIds.size() - 1; i >= 0; i--) {
            remoteStorage.copyCommitFromRemote(remotePath, newIds.get(i));
            repository.addCommit(*remote.getCommits().find(newIds.get(i)));
        }

        string parentName = remoteNode->parentName;
        string forkId = remoteNode->forkCommitId;

        if (localNode == nullptr) {
            tree.addBranch(branchName, parentName, forkId);
            repository.indexBranch(branchName);
        } else {
            parentName = localNode->parentName;
            forkId = localNode->forkCommitId;
        }

        string stopId = forkId;

        if (localHead != "") {
            stopId = localHead;
        }

        MyArrayList<string> ownIds;
        current = remoteHead;

        while (current != "" && current != stopId) {
            Commit* commit = repository.getCommits().find(current);

            if (commit == nullptr) {
                throw RemoteException("Remote history is corrupted: missing commit " + current);
            }

            ownIds.add(current);
            current = commit->getParentHash();
        }

        for (int i = ownIds.size() - 1; i >= 0; i--) {
            tree.addCommit(branchName, ownIds.get(i));
        }

        repository.getRefTable().put(branchName, remoteHead);
        storage.saveBranch(branchName, remoteHead, parentName, forkId);

        bool isActive = !repository.isDetached() && repository.getHeadName() == branchName;

        if (isActive) {
            if (localHead != "") {
                Commit* oldHead = repository.getCommits().find(localHead);
                MyArrayList<TrackedFile> oldFiles = oldHead->getFiles().values();

                for (int i = 0; i < oldFiles.size(); i++) {
                    workspace.deleteFile(oldFiles.get(i).getPath());
                }
            }

            writeCommitFiles(repository.getCommits().find(remoteHead));
        }

        return "Pulled " + to_string(ownIds.size()) + " commit(s) into '" + branchName + "' (" + to_string(newIds.size()) + " downloaded)";
    }
};

}

#endif
