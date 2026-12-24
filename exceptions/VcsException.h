#ifndef VCSEXCEPTION_H
#define VCSEXCEPTION_H

#include <exception>
#include <string>

using namespace std;

namespace exceptions {

class VcsException : public exception {
private:
    string message;

public:
    VcsException(const string& text) {
        message = text;
    }

    const char* what() const noexcept override {
        return message.c_str();
    }
};

}

#endif
