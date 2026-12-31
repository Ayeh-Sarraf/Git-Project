#ifndef HISTORYSERVICE_H
#define HISTORYSERVICE_H

#include <string>
#include <ctime>
#include "CommitFinder.h"
#include "../core/Repository.h"
#include "../core/Commit.h"
#include "../core/TrackedFile.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include "../datastructures/MyPriorityQueue.h"
#include "../exceptions/InputException.h"

using namespace std;
using namespace core;
using namespace datastructures;
using namespace exceptions;

namespace service {

class HistoryService {
private:
    Repository& repository;

    string formatTime(long long milliseconds) {
        time_t seconds = (time_t)(milliseconds / 1000);
        tm* local = localtime(&seconds);

        if (local == nullptr) {
            return "unknown time";
        }

        char buffer[32];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", local);

        return string(buffer);
    }

    string toLower(const string& text) {
        string result = text;

        for (int i = 0; i < (int)result.size(); i++) {
            if (result[i] >= 'A' && result[i] <= 'Z') {
                result[i] = result[i] - 'A' + 'a';
            }
        }

        return result;
    }

    int countOccurrences(const string& text, const string& keyword) {
        int count = 0;
        int position = text.find(keyword);

        while (position != (int)string::npos) {
            count++;
            position = text.find(keyword, position + keyword.size());
        }

        return count;
    }

    MyArrayList<string> collectLogIds() {
        MyArrayList<string> ids;

        if (!repository.isDetached()) {
            return repository.getBranchTree().getLogIds(repository.getHeadName());
        }

        Commit* current = repository.getHeadCommit();

        while (current != nullptr) {
            ids.add(current->getId());

            if (!current->hasParent()) {
                break;
            }

            current = repository.getCommits().find(current->getParentHash());
        }

        return ids;
    }

public:
    HistoryService(Repository& currentRepository) : repository(currentRepository) {
    }

    string log() {
        if (repository.getCommits().isEmpty()) {
            return "No commits yet";
        }

        MyArrayList<string> ids = collectLogIds();

        if (ids.isEmpty()) {
            return "No commits yet";
        }

        string text = "";

        for (int i = 0; i < ids.size(); i++) {
            Commit* commit = repository.getCommits().find(ids.get(i));

            if (commit == nullptr) {
                continue;
            }

            if (text != "") {
                text = text + "\n";
            }

            text = text + "commit " + commit->getId().substr(0, 7) + " " + commit->getAuthor() + " " + formatTime(commit->getTimestamp());
            text = text + "\n " + commit->getMessage();
        }

        return text;
    }

    string show(const string& idText) {
        Commit* commit = CommitFinder::find(repository, idText);
        Commit* parent = nullptr;

        if (commit->hasParent()) {
            parent = repository.getCommits().find(commit->getParentHash());
        }

        string text = "commit " + commit->getId() + "\n";
        text = text + "Author: " + commit->getAuthor() + "\n";
        text = text + "Date: " + formatTime(commit->getTimestamp()) + "\n\n";
        text = text + "    " + commit->getMessage() + "\n\n";
        text = text + "Changed files:";

        AVLTree<string> changes;
        MyArrayList<TrackedFile> files = commit->getFiles().values();

        for (int i = 0; i < files.size(); i++) {
            TrackedFile file = files.get(i);

            if (file.getSourceCommitId() != commit->getId()) {
                continue;
            }

            string label = "added";

            if (parent != nullptr && parent->findFile(file.getPath()) != nullptr) {
                label = "modified";
            }

            changes.insert(file.getPath(), label);
        }

        if (parent != nullptr) {
            MyArrayList<TrackedFile> parentFiles = parent->getFiles().values();

            for (int i = 0; i < parentFiles.size(); i++) {
                string path = parentFiles.get(i).getPath();

                if (commit->findFile(path) == nullptr) {
                    changes.insert(path, "deleted");
                }
            }
        }

        if (changes.isEmpty()) {
            return text + "\n  (no file changes)";
        }

        MyArrayList<string> paths = changes.keys();

        for (int i = 0; i < paths.size(); i++) {
            text = text + "\n  " + *changes.find(paths.get(i)) + ": " + paths.get(i);
        }

        return text;
    }

    string searchPrefix(const string& prefix) {
        if (prefix == "") {
            throw InputException("Prefix cannot be empty");
        }

        AVLTree<int> branchSet;
        MyArrayList<string> branchNames = repository.getBranchTrie().findByPrefix(prefix);

        for (int i = 0; i < branchNames.size(); i++) {
            branchSet.insert(branchNames.get(i), 0);
        }

        AVLTree<int> commitSet;
        MyArrayList<string> commitIds = repository.getCommitTrie().findByPrefix(prefix);

        for (int i = 0; i < commitIds.size(); i++) {
            commitSet.insert(commitIds.get(i), 0);
        }

        if (branchSet.isEmpty() && commitSet.isEmpty()) {
            return "No matches for prefix: " + prefix;
        }

        string text = "";

        if (!branchSet.isEmpty()) {
            text = "Branches:";
            MyArrayList<string> sortedBranches = branchSet.keys();

            for (int i = 0; i < sortedBranches.size(); i++) {
                text = text + "\n  " + sortedBranches.get(i);
            }
        }

        if (!commitSet.isEmpty()) {
            if (text != "") {
                text = text + "\n";
            }

            text = text + "Commits:";
            MyArrayList<string> uniqueIds = commitSet.keys();
            MyPriorityQueue<string> queue;

            for (int i = 0; i < uniqueIds.size(); i++) {
                Commit* commit = repository.getCommits().find(uniqueIds.get(i));
                queue.push(commit->getId(), commit->getTimestamp(), 0);
            }

            while (!queue.isEmpty()) {
                Commit* commit = repository.getCommits().find(queue.pop());
                text = text + "\n  " + commit->getId().substr(0, 7) + " " + commit->getMessage();
            }
        }

        return text;
    }

    string search(const string& keyword) {
        if (keyword == "") {
            throw InputException("Keyword cannot be empty");
        }

        if (repository.getCommits().isEmpty()) {
            return "No commits yet";
        }

        string lowerKeyword = toLower(keyword);
        MyArrayList<Commit> commits = repository.getCommits().values();
        MyPriorityQueue<string> queue;
        AVLTree<int> scores;

        for (int i = 0; i < commits.size(); i++) {
            Commit commit = commits.get(i);
            int score = countOccurrences(toLower(commit.getMessage()), lowerKeyword);

            if (score > 0) {
                queue.push(commit.getId(), score, commit.getTimestamp());
                scores.insert(commit.getId(), score);
            }
        }

        if (queue.isEmpty()) {
            return "No commits match: " + keyword;
        }

        string text = "";

        while (!queue.isEmpty()) {
            string id = queue.pop();
            Commit* commit = repository.getCommits().find(id);

            if (text != "") {
                text = text + "\n";
            }

            text = text + id.substr(0, 7) + " (" + to_string(*scores.find(id)) + ") " + commit->getMessage();
        }

        return text;
    }
};

}

#endif
