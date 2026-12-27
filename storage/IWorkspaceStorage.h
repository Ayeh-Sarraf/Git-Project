#ifndef IWORKSPACESTORAGE_H
#define IWORKSPACESTORAGE_H

#include <string>
#include "../datastructures/MyArrayList.h"

using namespace std;
using namespace datastructures;

namespace storage {

class IWorkspaceStorage {
public:
    virtual ~IWorkspaceStorage() {
    }

    virtual MyArrayList<string> listFiles() = 0;
    virtual bool fileExists(const string& path) = 0;
    virtual string readFile(const string& path) = 0;
    virtual void writeFile(const string& path, const string& content) = 0;
    virtual void deleteFile(const string& path) = 0;
};

}

#endif
