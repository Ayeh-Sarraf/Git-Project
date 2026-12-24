#ifndef BRANCHTREE_H
#define BRANCHTREE_H

#include <string>
#include "MyArrayList.h"
#include "MyLinkedList.h"
#include "MyHashMap.h"
#include "../exceptions/VcsException.h"

using namespace std;
using namespace exceptions;

namespace datastructures {

class BranchTree {
public:
    struct BranchNode {
        string name;
        string parentName;
        string forkCommitId;
        MyLinkedList<string> commits;
        MyArrayList<BranchNode*> children;
    };

private:
    MyHashMap<BranchNode*> nodes;
    MyArrayList<string> order;

    BranchNode* mustGet(const string& name) {
        BranchNode* node = find(name);

        if (node == nullptr) {
            throw VcsException("Branch not found");
        }

        return node;
    }

    MyLinkedList<string>::Node* findInList(BranchNode* node, const string& id) {
        MyLinkedList<string>::Node* current = node->commits.getTail();

        while (current != nullptr) {
            if (current->value == id) {
                return current;
            }

            current = current->prev;
        }

        return nullptr;
    }

    BranchNode* findOwner(const string& startName, const string& commitId) {
        BranchNode* current = find(startName);

        while (current != nullptr) {
            if (findInList(current, commitId) != nullptr) {
                return current;
            }

            if (current->parentName == "") {
                return nullptr;
            }

            current = find(current->parentName);
        }

        return nullptr;
    }

public:
    BranchTree() {
    }

    BranchTree(const BranchTree& other) = delete;

    BranchTree& operator=(const BranchTree& other) = delete;

    ~BranchTree() {
        clear();
    }

    BranchNode* find(const string& name) {
        BranchNode** found = nodes.find(name);

        if (found == nullptr) {
            return nullptr;
        }

        return *found;
    }

    bool contains(const string& name) {
        return find(name) != nullptr;
    }

    void addRoot(const string& name) {
        if (order.size() > 0) {
            throw VcsException("Root branch already exists");
        }

        BranchNode* created = new BranchNode();
        created->name = name;
        created->parentName = "";
        created->forkCommitId = "";

        nodes.put(name, created);
        order.add(name);
    }

    void addBranch(const string& name, const string& parentName, const string& forkCommitId) {
        if (contains(name)) {
            throw VcsException("Branch already exists");
        }

        BranchNode* parent = mustGet(parentName);

        BranchNode* created = new BranchNode();
        created->name = name;
        created->parentName = parentName;
        created->forkCommitId = forkCommitId;

        parent->children.add(created);
        nodes.put(name, created);
        order.add(name);
    }

    void addCommit(const string& name, const string& commitId) {
        BranchNode* node = mustGet(name);
        node->commits.addLast(commitId);
    }

    string getHeadCommit(const string& name) {
        BranchNode* node = mustGet(name);

        if (node->commits.isEmpty()) {
            return node->forkCommitId;
        }

        return node->commits.getLast();
    }

    MyArrayList<string> getLogIds(const string& name) {
        MyArrayList<string> result;
        BranchNode* current = mustGet(name);
        MyLinkedList<string>::Node* position = current->commits.getTail();

        while (true) {
            while (position != nullptr) {
                result.add(position->value);
                position = position->prev;
            }

            if (current->parentName == "") {
                break;
            }

            string forkId = current->forkCommitId;
            BranchNode* owner = findOwner(current->parentName, forkId);

            if (owner == nullptr) {
                break;
            }

            position = findInList(owner, forkId);
            current = owner;
        }

        return result;
    }

    MyArrayList<string> getNames() const {
        return order;
    }

    int size() const {
        return order.size();
    }

    bool isEmpty() const {
        return order.size() == 0;
    }

    void clear() {
        for (int i = 0; i < order.size(); i++) {
            BranchNode* node = find(order.get(i));
            delete node;
        }

        nodes.clear();
        order.clear();
    }
};

}

#endif
