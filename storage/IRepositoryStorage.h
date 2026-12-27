#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "../core/Config.h"
#include "../core/Repository.h"
#include "../core/StagingArea.h"

using namespace std;
using namespace core;

namespace storage {

class IRepositoryStorage {
public:
    virtual ~IRepositoryStorage() {
    }

    virtual bool isInitialized() = 0;
    virtual string getRepositoryPath() = 0;
    virtual void createRepository() = 0;
    virtual void loadRepository(Repository& repository) = 0;
    virtual Config loadConfig() = 0;
    virtual void saveConfig(const Config& config) = 0;
    virtual void saveStaging(StagingArea& staging) = 0;
    virtual void writeStagedFile(const string& path, const string& content) = 0;
    virtual void deleteStagedFile(const string& path) = 0;
};

}

#endif
