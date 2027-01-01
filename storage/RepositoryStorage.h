#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include "TextUtils.h"
#include "../core/ChangeType.h"
#include "../core/Commit.h"
#include "../core/TrackedFile.h"
#include "../exceptions/StorageException.h"

using namespace std;
using namespace core;
using namespace datastructures;
using namespace exceptions;

namespace storage {

class RepositoryStorage : public IRepositoryStorage {
private:
    FileManager& manager;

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

    Commit parseCommit(const string& id, const string& text) {
        MyArrayList<string> lines = TextUtils::splitLines(text);
        MyArrayList<string> fileLines;
        string parent = "";
        string author = "";
        string message = "";
        long long time = 0;
        bool inFiles = false;

        for (int i = 0; i < lines.size(); i++) {
            string line = lines.get(i);

            if (inFiles) {
                fileLines.add(line);
            } else if (line == "files") {
                inFiles = true;
            } else {
                int position = line.find('=');

                if (position == (int)string::npos) {
                    continue;
                }

                string key = line.substr(0, position);
                string value = line.substr(position + 1);

                if (key == "parent") {
                    parent = value;
                } else if (key == "author") {
                    author = value;
                } else if (key == "message") {
                    message = value;
                } else if (key == "time") {
                    try {
                        time = stoll(value);
                    } catch (exception& e) {
                        throw StorageException("Corrupted commit: " + id);
                    }
                }
            }
        }

        Commit commit(parent, author, time, message);
        commit.setId(id);

        for (int i = 0; i < fileLines.size(); i++) {
            string line = fileLines.get(i);
            int first = line.find('|');
            int second = line.find('|', first + 1);

            if (first == (int)string::npos || second == (int)string::npos) {
                continue;
            }

            string hash = line.substr(0, first);
            string source = line.substr(first + 1, second - first - 1);
            string path = line.substr(second + 1);

            commit.addFile(TrackedFile(path, hash, source));
        }

        return commit;
    }

    void loadCommits(Repository& repository) {
        MyArrayList<string> ids = manager.listFolderNames(".mygit/commits");

        for (int i = 0; i < ids.size(); i++) {
            string id = ids.get(i);
            string metaPath = ".mygit/commits/" + id + "/meta";

            if (!manager.exists(metaPath)) {
                continue;
            }

            Commit commit = parseCommit(id, manager.readFile(metaPath));
            repository.addCommit(commit);
        }
    }

    void rebuildBranchList(Repository& repository, const string& name, const string& head, const string& fork) {
        MyArrayList<string> ids;
        string current = head;
        int steps = 0;

        while (current != "" && current != fork) {
            Commit* commit = repository.getCommits().find(current);

            if (commit == nullptr) {
                throw StorageException("Corrupted repository: missing commit " + current);
            }

            ids.add(current);
            current = commit->getParentHash();
            steps++;

            if (steps > repository.getCommits().size()) {
                throw StorageException("Corrupted repository: commit chain loop");
            }
        }

        for (int i = ids.size() - 1; i >= 0; i--) {
            repository.getBranchTree().addCommit(name, ids.get(i));
        }
    }

    void loadBranches(Repository& repository) {
        MyArrayList<string> names = manager.listFileNames(".mygit/refs/heads");
        MyArrayList<string> parents;
        MyArrayList<string> forks;
        MyArrayList<string> heads;
        MyArrayList<int> added;
        int remaining = 0;

        for (int i = 0; i < names.size(); i++) {
            string parent = "";
            string fork = "";
            string head = "";

            MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/refs/heads/" + names.get(i)));

            for (int j = 0; j < lines.size(); j++) {
                string line = lines.get(j);
                int position = line.find('=');

                if (position == (int)string::npos) {
                    continue;
                }

                string key = line.substr(0, position);
                string value = line.substr(position + 1);

                if (key == "commit") {
                    head = value;
                } else if (key == "parent") {
                    parent = value;
                } else if (key == "fork") {
                    fork = value;
                }
            }

            parents.add(parent);
            forks.add(fork);
            heads.add(head);

            if (names.get(i) == "main") {
                added.add(1);
            } else {
                added.add(0);
                remaining++;
            }
        }

        BranchTree& tree = repository.getBranchTree();
        bool progress = true;

        while (remaining > 0 && progress) {
            progress = false;

            for (int i = 0; i < names.size(); i++) {
                if (added.get(i) == 0 && tree.contains(parents.get(i))) {
                    tree.addBranch(names.get(i), parents.get(i), forks.get(i));
                    repository.indexBranch(names.get(i));
                    added.set(i, 1);
                    remaining--;
                    progress = true;
                }
            }
        }

        if (remaining > 0) {
            throw StorageException("Corrupted branches: unknown parent branch");
        }

        for (int i = 0; i < names.size(); i++) {
            if (heads.get(i) != "") {
                repository.getRefTable().put(names.get(i), heads.get(i));
            }

            rebuildBranchList(repository, names.get(i), heads.get(i), forks.get(i));
        }
    }

    void loadMergeState(MergeState& state) {
        if (!manager.exists(".mygit/STATE_MERGE")) {
            return;
        }

        MyArrayList<string> lines = TextUtils::splitLines(manager.readFile(".mygit/STATE_MERGE"));
        string source = "";
        string base = "";
        string sourceCommit = "";
        MyArrayList<string> conflicts;

        for (int i = 0; i < lines.size(); i++) {
            string line = lines.get(i);
            int position = line.find('=');

            if (position == (int)string::npos) {
                continue;
            }

            string key = line.substr(0, position);
            string value = line.substr(position + 1);

            if (key == "source") {
                source = value;
            } else if (key == "base") {
                base = value;
            } else if (key == "sourceCommit") {
                sourceCommit = value;
            } else if (key == "conflict") {
                conflicts.add(value);
            }
        }

        state.start(source, base, sourceCommit);

        for (int i = 0; i < conflicts.size(); i++) {
            state.addConflict(conflicts.get(i));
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
    RepositoryStorage(FileManager& fileManager) : manager(fileManager) {
    }

    void switchRoot(const string& newRoot) override {
        manager.setRoot(newRoot);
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
        loadCommits(repository);
        loadBranches(repository);
        loadStaging(repository.getStaging());
        loadMergeState(repository.getMergeState());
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

        if (!manager.isFile(stagedPath)) {
            return;
        }

        manager.deleteFile(stagedPath);
        manager.removeEmptyParents(stagedPath, ".mygit/staging/files");
    }

    string readStagedFile(const string& path) override {
        return manager.readFile(".mygit/staging/files/" + path);
    }

    void clearStaging() override {
        manager.deleteDirectory(".mygit/staging");
        manager.createDirectory(".mygit/staging");
    }

    void copyStagedFileToCommit(const string& commitId, const string& path) override {
        manager.copyFile(".mygit/staging/files/" + path, ".mygit/commits/" + commitId + "/files/" + path);
    }

    string readCommitFile(const string& commitId, const string& path) override {
        return manager.readFile(".mygit/commits/" + commitId + "/files/" + path);
    }

    void saveCommit(Commit& commit) override {
        string text = "parent=" + commit.getParentHash() + "\n";
        text = text + "author=" + commit.getAuthor() + "\n";
        text = text + "time=" + to_string(commit.getTimestamp()) + "\n";
        text = text + "message=" + commit.getMessage() + "\n";
        text = text + "files\n";

        MyArrayList<TrackedFile> files = commit.getFiles().values();

        for (int i = 0; i < files.size(); i++) {
            TrackedFile file = files.get(i);
            text = text + file.getHash() + "|" + file.getSourceCommitId() + "|" + file.getPath() + "\n";
        }

        manager.writeFile(".mygit/commits/" + commit.getId() + "/meta", text);
    }

    void saveMergeState(MergeState& state) override {
        string text = "source=" + state.getSourceBranch() + "\n";
        text = text + "base=" + state.getBaseCommitId() + "\n";
        text = text + "sourceCommit=" + state.getSourceCommitId() + "\n";

        MyArrayList<string> conflicts = state.getConflicts();

        for (int i = 0; i < conflicts.size(); i++) {
            text = text + "conflict=" + conflicts.get(i) + "\n";
        }

        manager.writeFile(".mygit/STATE_MERGE", text);
    }

    void clearMergeState() override {
        manager.deleteFile(".mygit/STATE_MERGE");
    }

    void saveHead(const string& name, bool detached) override {
        if (detached) {
            manager.writeFile(".mygit/HEAD", name);
        } else {
            manager.writeFile(".mygit/HEAD", "ref: " + name);
        }
    }

    void saveBranch(const string& name, const string& commitId, const string& parentName, const string& forkCommitId) override {
        string text = "commit=" + commitId + "\n";
        text = text + "parent=" + parentName + "\n";
        text = text + "fork=" + forkCommitId + "\n";

        manager.writeFile(".mygit/refs/heads/" + name, text);
    }
};

}

#endif
