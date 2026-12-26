#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "../core/Config.h"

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
    virtual Config loadConfig() = 0;
    virtual void saveConfig(const Config& config) = 0;
};

}

#endif
