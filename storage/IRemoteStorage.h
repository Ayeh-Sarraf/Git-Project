#ifndef IREMOTESTORAGE_H
#define IREMOTESTORAGE_H

#include <string>
#include "../core/Repository.h"
#include "../core/PullRequest.h"
#include "../datastructures/MyArrayList.h"

using namespace std;
using namespace core;
using namespace datastructures;

namespace storage {

class IRemoteStorage {
public:
    virtual ~IRemoteStorage() {
    }

    virtual string resolvePath(const string& text) = 0;
    virtual bool isRepository(const string& path) = 0;
    virtual bool isUsableFolder(const string& path) = 0;
    virtual void createRemote(const string& path) = 0;
    virtual void loadRemote(const string& path, Repository& remote) = 0;
    virtual void copyCommitToRemote(const string& path, const string& commitId) = 0;
    virtual void copyCommitFromRemote(const string& path, const string& commitId) = 0;
    virtual void saveRemoteBranch(const string& path, const string& name, const string& commitId,
                                  const string& parentName, const string& forkCommitId) = 0;
    virtual void cloneInto(const string& remotePath, const string& destinationPath) = 0;
    virtual void savePullRequest(const string& path, const PullRequest& request) = 0;
    virtual MyArrayList<PullRequest> loadPullRequests(const string& path) = 0;
};

}

#endif
