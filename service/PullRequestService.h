#ifndef PULLREQUESTSERVICE_H
#define PULLREQUESTSERVICE_H

#include <string>
#include "../storage/IRepositoryStorage.h"
#include "../storage/IRemoteStorage.h"
#include "../core/Repository.h"
#include "../core/PullRequest.h"
#include "../algorithms/AncestorFinder.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/RemoteException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace algorithms;
using namespace datastructures;
using namespace exceptions;

namespace service {

class PullRequestService {
private:
    Repository& repository;
    IRepositoryStorage& storage;
    IRemoteStorage& remoteStorage;

    string getRemotePath() {
        string path = storage.loadConfig().getRemotePath();

        if (path == "") {
            throw RemoteException("No remote registered. Run: git remote <path>");
        }

        if (!remoteStorage.isRepository(path)) {
            throw RemoteException("Remote repository not found: " + path);
        }

        return path;
    }

    int findIndex(MyArrayList<PullRequest>& requests, int id) {
        for (int i = 0; i < requests.size(); i++) {
            if (requests.get(i).getId() == id) {
                return i;
            }
        }

        throw RemoteException("Pull request not found: #" + to_string(id));
    }

public:
    PullRequestService(Repository& currentRepository, IRepositoryStorage& repositoryStorage,
                       IRemoteStorage& currentRemoteStorage)
        : repository(currentRepository), storage(repositoryStorage), remoteStorage(currentRemoteStorage) {
    }

    string create(const string& source, const string& target, const string& title) {
        if (source == "" || target == "") {
            throw InputException("Branch names cannot be empty");
        }

        if (title == "") {
            throw InputException("Title cannot be empty");
        }

        if (source == target) {
            throw RemoteException("Source and target branches must be different");
        }

        string path = getRemotePath();
        Repository remote;
        remoteStorage.loadRemote(path, remote);

        string* sourceHead = remote.getRefTable().find(source);
        string* targetHead = remote.getRefTable().find(target);

        if (sourceHead == nullptr) {
            throw RemoteException("Branch '" + source + "' is not pushed to the remote");
        }

        if (targetHead == nullptr) {
            throw RemoteException("Branch '" + target + "' is not pushed to the remote");
        }

        MyArrayList<PullRequest> requests = remoteStorage.loadPullRequests(path);
        int maxId = 0;

        for (int i = 0; i < requests.size(); i++) {
            if (requests.get(i).isOpen()) {
                throw RemoteException("There is already an open pull request: #" + to_string(requests.get(i).getId()));
            }

            if (requests.get(i).getId() > maxId) {
                maxId = requests.get(i).getId();
            }
        }

        if (!AncestorFinder::isAncestor(remote.getCommits(), *targetHead, *sourceHead)) {
            throw RemoteException("Not a fast-forward: the target branch has commits that '" + source + "' does not have");
        }

        PullRequest request(maxId + 1, title, source, target);
        remoteStorage.savePullRequest(path, request);

        return "Pull request #" + to_string(request.getId()) + " created: " + source + " -> " + target;
    }

    string list() {
        string path = getRemotePath();
        MyArrayList<PullRequest> requests = remoteStorage.loadPullRequests(path);

        if (requests.isEmpty()) {
            return "No pull requests";
        }

        AVLTree<int> order;

        for (int i = 0; i < requests.size(); i++) {
            string key = to_string(1000000 + requests.get(i).getId());
            order.insert(key, i);
        }

        MyArrayList<int> indexes = order.values();
        string text = "";

        for (int i = 0; i < indexes.size(); i++) {
            PullRequest request = requests.get(indexes.get(i));

            if (text != "") {
                text = text + "\n";
            }

            text = text + "#" + to_string(request.getId()) + " [" + request.getStatus() + "] " + request.getTitle();
            text = text + " (" + request.getSourceBranch() + " -> " + request.getTargetBranch() + ")";
        }

        return text;
    }

    string reject(int id) {
        string path = getRemotePath();
        MyArrayList<PullRequest> requests = remoteStorage.loadPullRequests(path);
        PullRequest request = requests.get(findIndex(requests, id));

        if (!request.isOpen()) {
            throw RemoteException("Pull request #" + to_string(id) + " is not open");
        }

        request.setStatus(STATUS_REJECTED);
        remoteStorage.savePullRequest(path, request);

        return "Pull request #" + to_string(id) + " rejected";
    }

    string accept(int id) {
        string path = getRemotePath();
        MyArrayList<PullRequest> requests = remoteStorage.loadPullRequests(path);
        PullRequest request = requests.get(findIndex(requests, id));

        if (!request.isOpen()) {
            throw RemoteException("Pull request #" + to_string(id) + " is not open");
        }

        Repository remote;
        remoteStorage.loadRemote(path, remote);

        string* sourceHead = remote.getRefTable().find(request.getSourceBranch());
        string* targetHead = remote.getRefTable().find(request.getTargetBranch());
        BranchTree::BranchNode* targetNode = remote.getBranchTree().find(request.getTargetBranch());

        if (sourceHead == nullptr || targetHead == nullptr || targetNode == nullptr) {
            throw RemoteException("The branches of this pull request are missing on the remote");
        }

        if (!AncestorFinder::isAncestor(remote.getCommits(), *targetHead, *sourceHead)) {
            throw RemoteException("Cannot accept: not a fast-forward. Merge the branches locally and push");
        }

        remoteStorage.saveRemoteBranch(path, request.getTargetBranch(), *sourceHead, targetNode->parentName, targetNode->forkCommitId);

        request.setStatus(STATUS_MERGED);
        remoteStorage.savePullRequest(path, request);

        return "Pull request #" + to_string(id) + " merged: '" + request.getTargetBranch() + "' now points to " + sourceHead->substr(0, 7);
    }
};

}

#endif
