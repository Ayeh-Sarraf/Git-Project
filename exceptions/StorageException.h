#ifndef STORAGEEXCEPTION_H
#define STORAGEEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

    class StorageException : public VcsException {
    public:
        StorageException(const string& text) : VcsException(text) {
        }
    };

}

#endif