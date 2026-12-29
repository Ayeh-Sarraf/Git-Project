#ifndef COMMITFINDER_H
#define COMMITFINDER_H

#include <string>
#include "../core/Repository.h"
#include "../core/Commit.h"
#include "../datastructures/MyArrayList.h"
#include "../exceptions/InputException.h"
#include "../exceptions/CommitException.h"

using namespace std;
using namespace core;
using namespace datastructures;
using namespace exceptions;

namespace service {

class CommitFinder {
public:
    static Commit* findOrNull(Repository& repository, const string& text, int& matches) {
        matches = 0;

        if (text == "") {
            return nullptr;
        }

        Commit* exact = repository.getCommits().find(text);

        if (exact != nullptr) {
            matches = 1;
            return exact;
        }

        if (text.size() < 4) {
            return nullptr;
        }

        MyArrayList<string> ids = repository.getCommits().keys();
        Commit* found = nullptr;

        for (int i = 0; i < ids.size(); i++) {
            if (ids.get(i).rfind(text, 0) == 0) {
                matches++;
                found = repository.getCommits().find(ids.get(i));
            }
        }

        if (matches == 1) {
            return found;
        }

        return nullptr;
    }

    static Commit* find(Repository& repository, const string& text) {
        if (repository.getCommits().isEmpty()) {
            throw CommitException("No commits yet");
        }

        if (text == "") {
            throw InputException("Commit id cannot be empty");
        }

        int matches = 0;
        Commit* found = findOrNull(repository, text, matches);

        if (matches == 0 && text.size() < 4) {
            throw CommitException("Invalid commit id: " + text + " (use at least 4 characters)");
        }

        if (matches == 0) {
            throw CommitException("Invalid commit id: " + text);
        }

        if (matches > 1) {
            throw CommitException("Commit id is ambiguous: " + text);
        }

        return found;
    }
};

}

#endif
