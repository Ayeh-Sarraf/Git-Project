#ifndef REMOTESTORAGE_H
#define REMOTESTORAGE_H

#include <string>
#include "IRemoteStorage.h"
#include "RepositoryStorage.h"
#include "FileManager.h"
#include "TextUtils.h"
#include "../core/Config.h"

using namespace std;
using namespace core;
using namespace datastructures;

namespace storage {

class RemoteStorage : public IRemoteStorage {
private:
    FileManager& localManager;

    void copyCommitFolder(FileManager& from, FileManager& to, const string& commitId) {
        string folder = ".mygit/commits/" + commitId;
        MyArrayList<string> files = from.listFilesRecursive(folder);

        for (int i = 0; i < files.size(); i++) {
            if (files.get(i) == "meta") {
                continue;
            }

            to.writeFile(folder + "/" + files.get(i), from.readFile(folder + "/" + files.get(i)));
        }

        to.writeFile(folder + "/meta", from.readFile(folder + "/meta"));
    }

public:
    RemoteStorage(FileManager& manager) : localManager(manager) {
    }

    string resolvePath(const string& text) override {
        return localManager.resolvePath(text);
    }

    bool isRepository(const string& path) override {
        FileManager manager(path);
        return manager.exists(".mygit/HEAD");
    }

    bool isUsableFolder(const string& path) override {
        FileManager manager(path);

        if (!manager.exists("")) {
            return true;
        }

        return manager.isEmptyDirectory();
    }

    void createRemote(const string& path) override {
        FileManager manager(path);
        RepositoryStorage storage(manager);

        storage.createRepository();
        manager.createDirectory(".mygit/requests-pull");
    }

    void loadRemote(const string& path, Repository& remote) override {
        FileManager manager(path);
        RepositoryStorage storage(manager);

        storage.loadRepository(remote);
    }

    void copyCommitToRemote(const string& path, const string& commitId) override {
        FileManager remoteManager(path);
        copyCommitFolder(localManager, remoteManager, commitId);
    }

    void copyCommitFromRemote(const string& path, const string& commitId) override {
        FileManager remoteManager(path);
        copyCommitFolder(remoteManager, localManager, commitId);
    }

    void saveRemoteBranch(const string& path, const string& name, const string& commitId,
                          const string& parentName, const string& forkCommitId) override {
        FileManager manager(path);
        RepositoryStorage storage(manager);

        storage.saveBranch(name, commitId, parentName, forkCommitId);
    }

    void cloneInto(const string& remotePath, const string& destinationPath) override {
        FileManager source(remotePath);
        FileManager destination(destinationPath);
        RepositoryStorage destinationStorage(destination);

        destinationStorage.createRepository();

        MyArrayList<string> ids = source.listFolderNames(".mygit/commits");

        for (int i = 0; i < ids.size(); i++) {
            if (source.exists(".mygit/commits/" + ids.get(i) + "/meta")) {
                copyCommitFolder(source, destination, ids.get(i));
            }
        }

        MyArrayList<string> names = source.listFileNames(".mygit/refs/heads");

        for (int i = 0; i < names.size(); i++) {
            string file = ".mygit/refs/heads/" + names.get(i);
            destination.writeFile(file, source.readFile(file));
        }

        Config config;
        config.setRemotePath(remotePath);
        destinationStorage.saveConfig(config);
    }

    void savePullRequest(const string& path, const PullRequest& request) override {
        FileManager manager(path);

        string text = "title=" + request.getTitle() + "\n";
        text = text + "source=" + request.getSourceBranch() + "\n";
        text = text + "target=" + request.getTargetBranch() + "\n";
        text = text + "status=" + request.getStatus() + "\n";

        manager.writeFile(".mygit/requests-pull/" + to_string(request.getId()), text);
    }

    MyArrayList<PullRequest> loadPullRequests(const string& path) override {
        MyArrayList<PullRequest> result;
        FileManager manager(path);
        MyArrayList<string> names = manager.listFileNames(".mygit/requests-pull");

        for (int i = 0; i < names.size(); i++) {
            int id = 0;

            try {
                id = stoi(names.get(i));
            } catch (exception& e) {
                continue;
            }

            string title = "";
            string source = "";
            string target = "";
            string status = STATUS_OPEN;

            MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/requests-pull/" + names.get(i)));

            for (int j = 0; j < lines.size(); j++) {
                string line = lines.get(j);
                int position = line.find('=');

                if (position == (int)string::npos) {
                    continue;
                }

                string key = line.substr(0, position);
                string value = line.substr(position + 1);

                if (key == "title") {
                    title = value;
                } else if (key == "source") {
                    source = value;
                } else if (key == "target") {
                    target = value;
                } else if (key == "status") {
                    status = value;
                }
            }

            PullRequest request(id, title, source, target);
            request.setStatus(status);
            result.add(request);
        }

        return result;
    }
};

}

#endif
