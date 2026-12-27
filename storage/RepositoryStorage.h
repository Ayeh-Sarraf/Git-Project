#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include "TextUtils.h"
#include "../core/ChangeType.h"
#include "../exceptions/StorageException.h"

using namespace std;
using namespace core;
using namespace datastructures;
using namespace exceptions;

namespace storage {

class RepositoryStorage : public IRepositoryStorage {
private:
    FileManager manager;

    void loadHead(Repository& repository) {
        MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/HEAD"));

        if (lines.isEmpty()) {
            throw StorageException("HEAD file is empty");
        }

        string first = lines.get(0);

        if (first.rfind("ref: ", 0) == 0) {
            repository.setHead(first.substr(5), false);
        } else {
            repository.setHead(first, true);
        }
    }

    void loadStaging(StagingArea& staging) {
        if (!manager.exists(".mygit/staging/INDEX")) {
            return;
        }

        MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/staging/INDEX"));

        for (int i = 0; i < lines.size(); i++) {
            string line = lines.get(i);
            int first = line.find('|');
            int second = line.find('|', first + 1);

            if (first == (int)string::npos || second == (int)string::npos) {
                continue;
            }

            string changeType = line.substr(0, first);
            string hash = line.substr(first + 1, second - first - 1);
            string path = line.substr(second + 1);

            staging.put(path, changeType, hash);
        }
    }

public:
    RepositoryStorage(const string& rootPath) : manager(rootPath) {
    }

    bool isInitialized() override {
        return manager.exists(".mygit/HEAD");
    }

    string getRepositoryPath() override {
        return manager.getRoot() + "/.mygit";
    }

    void createRepository() override {
        manager.createDirectory(".mygit/commits");
        manager.createDirectory(".mygit/staging");
        manager.createDirectory(".mygit/refs/heads");
        saveConfig(Config());
        manager.writeFile(".mygit/HEAD", "ref: main");
    }

    void loadRepository(Repository& repository) override {
        repository.reset();
        loadHead(repository);
        loadStaging(repository.getStaging());
    }

    Config loadConfig() override {
        Config config;

        if (!manager.exists(".mygit/config")) {
            return config;
        }

        MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/config"));
        string name = "";
        string email = "";

        for (int i = 0; i < lines.size(); i++) {
            string line = lines.get(i);
            int position = line.find('=');

            if (position == (int)string::npos) {
                continue;
            }

            string key = line.substr(0, position);
            string value = line.substr(position + 1);

            if (key == "name") {
                name = value;
            } else if (key == "email") {
                email = value;
            } else if (key == "remote") {
                config.setRemotePath(value);
            }
        }

        config.setUser(name, email);

        return config;
    }

    void saveConfig(const Config& config) override {
        string text = "name=" + config.getName() + "\n";
        text = text + "email=" + config.getEmail() + "\n";
        text = text + "remote=" + config.getRemotePath() + "\n";

        manager.writeFile(".mygit/config", text);
    }

    void saveStaging(StagingArea& staging) override {
        MyArrayList<StagedEntry> entries = staging.getEntries();
        string text = "";

        for (int i = 0; i < entries.size(); i++) {
            StagedEntry entry = entries.get(i);
            text = text + entry.getChangeType() + "|" + entry.getHash() + "|" + entry.getPath() + "\n";
        }

        manager.writeFile(".mygit/staging/INDEX", text);
    }

    void writeStagedFile(const string& path, const string& content) override {
        manager.writeFile(".mygit/staging/files/" + path, content);
    }

    void deleteStagedFile(const string& path) override {
        string stagedPath = ".mygit/staging/files/" + path;

        manager.deleteFile(stagedPath);
        manager.removeEmptyParents(stagedPath, ".mygit/staging/files");
    }
};

}

#endif
