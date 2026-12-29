#ifndef MERGEEXCEPTION_H
#define MERGEEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class MergeException : public VcsException {
public:
    MergeException(const string& text) : VcsException(text) {
    }
};

}

#endif
