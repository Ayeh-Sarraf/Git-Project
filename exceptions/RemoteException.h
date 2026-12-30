#ifndef REMOTEEXCEPTION_H
#define REMOTEEXCEPTION_H

#include <string>
#include "VcsException.h"

using namespace std;

namespace exceptions {

class RemoteException : public VcsException {
public:
    RemoteException(const string& text) : VcsException(text) {
    }
};

}

#endif
