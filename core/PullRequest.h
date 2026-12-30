#ifndef PULLREQUEST_H
#define PULLREQUEST_H

#include <string>

using namespace std;

namespace core {

const string STATUS_OPEN = "OPEN";
const string STATUS_MERGED = "MERGED";
const string STATUS_REJECTED = "REJECTED";

class PullRequest {
private:
    int id;
    string title;
    string sourceBranch;
    string targetBranch;
    string status;

public:
    PullRequest() {
        id = 0;
        status = STATUS_OPEN;
    }

    PullRequest(int requestId, const string& requestTitle, const string& source, const string& target) {
        id = requestId;
        title = requestTitle;
        sourceBranch = source;
        targetBranch = target;
        status = STATUS_OPEN;
    }

    int getId() const {
        return id;
    }

    string getTitle() const {
        return title;
    }

    string getSourceBranch() const {
        return sourceBranch;
    }

    string getTargetBranch() const {
        return targetBranch;
    }

    string getStatus() const {
        return status;
    }

    void setStatus(const string& newStatus) {
        status = newStatus;
    }

    bool isOpen() const {
        return status == STATUS_OPEN;
    }
};

}

#endif
