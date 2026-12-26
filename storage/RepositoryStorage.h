#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include "TextUtils.h"

using namespace std;
using namespace core;
using namespace datastructures;

namespace storage {

class RepositoryStorage : public IRepositoryStorage {
private:
    FileManager manager;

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
};

}

#endif
