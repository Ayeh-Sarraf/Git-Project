#ifndef COMMITEXCEPTION_H
#define COMMITEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class CommitException : public VcsException {
public:
    CommitException(const string& text) : VcsException(text) {
    }
};

}

#endif
