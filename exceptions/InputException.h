#ifndef INPUTEXCEPTION_H
#define INPUTEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class InputException : public VcsException {
public:
    InputException(const string& text) : VcsException(text) {
    }
};

}

#endif
