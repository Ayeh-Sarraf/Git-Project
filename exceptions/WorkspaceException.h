#ifndef WORKSPACEEXCEPTION_H
#define WORKSPACEEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class WorkspaceException : public VcsException {
public:
    WorkspaceException(const string& text) : VcsException(text) {
    }
};

}

#endif
