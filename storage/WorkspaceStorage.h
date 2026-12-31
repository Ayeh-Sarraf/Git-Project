#ifndef WORKSPACESTORAGE_H
#define WORKSPACESTORAGE_H

#include <string>
#include "IWorkspaceStorage.h"
#include "FileManager.h"

using namespace std;
using namespace datastructures;

namespace storage {

class WorkspaceStorage : public IWorkspaceStorage {
private:
    FileManager& manager;

public:
    WorkspaceStorage(FileManager& fileManager) : manager(fileManager) {
    }

    MyArrayList<string> listFiles() override {
        return manager.listFiles();
    }

    bool fileExists(const string& path) override {
        return manager.exists(path);
    }

    string readFile(const string& path) override {
        return manager.readFile(path);
    }

    void writeFile(const string& path, const string& content) override {
        manager.writeFile(path, content);
    }

    void deleteFile(const string& path) override {
        manager.deleteFile(path);
        manager.removeEmptyParents(path);
    }
};

}

#endif
