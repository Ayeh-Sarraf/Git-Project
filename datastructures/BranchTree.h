
#ifndef BRANCHTREE_H
#define BRANCHTREE_H

#include <string>
#include "MyArrayList.h"
#include "MyLinkedList.h"
#include "MyHashMap.h"
#include "../exceptions/VcsException.h"

using namespace std;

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

        if (!node) {
            throw VcsException("Branch not found");
        }

        return node;
    }

    MyLinkedList<string>::Node* findInList(BranchNode* node, const string& id) {
        MyLinkedList<string>::Node* current = node->commits.getTail();

        while (current) {
            if (current->value == id) {
                return current;
            }

            current = current->prev;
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
        return found ? *found : nullptr;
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
        mustGet(name)->commits.addLast(commitId);
    }

    string getHeadCommit(const string& name) {
        BranchNode* node = mustGet(name);

        return node->commits.isEmpty()
               ? node->forkCommitId
               : node->commits.getLast();
    }

    MyArrayList<string> getLogIds(const string& name) {
        MyArrayList<string> result;
        BranchNode* current = mustGet(name);
        MyLinkedList<string>::Node* position = current->commits.getTail();

        while (true) {
            while (position) {
                result.add(position->value);
                position = position->prev;
            }

            if (current->parentName.empty()) {
                break;
            }

            string forkId = current->forkCommitId;
            BranchNode* ancestor = find(current->parentName);
            position = nullptr;

            while (ancestor) {
                position = findInList(ancestor, forkId);

                if (position) {
                    break;
                }

                ancestor = ancestor->parentName.empty()
                           ? nullptr
                           : find(ancestor->parentName);
            }

            if (!ancestor) {
                break;
            }

            current = ancestor;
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

#endif
