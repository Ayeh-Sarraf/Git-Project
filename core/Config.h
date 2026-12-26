#ifndef CONFIG_H
#define CONFIG_H

#include <string>

using namespace std;

namespace core {

class Config {
private:
    string name;
    string email;
    string remotePath;

public:
    Config() {
    }

    string getName() const {
        return name;
    }

    string getEmail() const {
        return email;
    }

    string getRemotePath() const {
        return remotePath;
    }

    void setUser(const string& newName, const string& newEmail) {
        name = newName;
        email = newEmail;
    }

    void setRemotePath(const string& path) {
        remotePath = path;
    }

    bool hasUser() const {
        return name != "" && email != "";
    }
};

}

#endif
