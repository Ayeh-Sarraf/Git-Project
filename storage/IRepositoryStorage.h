#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "../core/Config.h"
#include "../core/Commit.h"
#include "../core/MergeState.h"
#include "../core/Repository.h"
#include "../core/StagingArea.h"

using namespace std;
using namespace core;

namespace storage {

class IRepositoryStorage {
public:
    virtual ~IRepositoryStorage() {
    }

    virtual void switchRoot(const string& newRoot) = 0;
    virtual bool isInitialized() = 0;
    virtual string getRepositoryPath() = 0;
    virtual void createRepository() = 0;
    virtual void loadRepository(Repository& repository) = 0;
    virtual Config loadConfig() = 0;
    virtual void saveConfig(const Config& config) = 0;
    virtual void saveStaging(StagingArea& staging) = 0;
    virtual void writeStagedFile(const string& path, const string& content) = 0;
    virtual string readStagedFile(const string& path) = 0;
    virtual void deleteStagedFile(const string& path) = 0;
    virtual void clearStaging() = 0;
    virtual void copyStagedFileToCommit(const string& commitId, const string& path) = 0;
    virtual string readCommitFile(const string& commitId, const string& path) = 0;
    virtual void saveCommit(Commit& commit) = 0;
    virtual void saveMergeState(MergeState& state) = 0;
    virtual void clearMergeState() = 0;
    virtual void saveHead(const string& name, bool detached) = 0;
    virtual void saveBranch(const string& name, const string& commitId, const string& parentName, const string& forkCommitId) = 0;
};

}

#endif
