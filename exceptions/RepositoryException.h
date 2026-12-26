#ifndef REPOSITORYEXCEPTION_H
#define REPOSITORYEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class RepositoryException : public VcsException {
public:
    RepositoryException(const string& text) : VcsException(text) {
    }
};

}

#endif
