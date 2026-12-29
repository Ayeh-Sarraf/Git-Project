#ifndef BRANCHEXCEPTION_H
#define BRANCHEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class BranchException : public VcsException {
public:
    BranchException(const string& text) : VcsException(text) {
    }
};

}

#endif
