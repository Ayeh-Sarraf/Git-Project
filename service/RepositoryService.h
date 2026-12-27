#ifndef REPOSITORYSERVICE_H
#define REPOSITORYSERVICE_H

#include <string>
#include "../storage/IRepositoryStorage.h"
#include "../core/Config.h"
#include "../core/Repository.h"
#include "../exceptions/RepositoryException.h"
#include "../exceptions/InputException.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace exceptions;

namespace service {

class RepositoryService {
private:
    IRepositoryStorage& storage;
    Repository& repository;

public:
    RepositoryService(IRepositoryStorage& repositoryStorage, Repository& currentRepository)
        : storage(repositoryStorage), repository(currentRepository) {
    }

    void requireInitialized() {
        if (!storage.isInitialized()) {
            throw RepositoryException("Repository is not initialized. Run: git init");
        }
    }

    string initRepository() {
        if (storage.isInitialized()) {
            throw RepositoryException("Repository is already initialized");
        }

        storage.createRepository();
        repository.reset();

        return "Initialized empty repository in " + storage.getRepositoryPath();
    }

    string registerUser(const string& name, const string& email) {
        requireInitialized();

        if (name == "") {
            throw InputException("Name cannot be empty");
        }

        if (email.find('@') == string::npos) {
            throw InputException("Email must contain @");
        }

        Config config = storage.loadConfig();
        config.setUser(name, email);
        storage.saveConfig(config);

        return "Author set to " + name + " <" + email + ">";
    }
};

}

#endif
