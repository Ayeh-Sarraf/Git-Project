#ifndef MYTRIE_H
#define MYTRIE_H

#include <string>
#include "MyArrayList.h"

using namespace std;

namespace datastructures {

class MyTrie {
private:
    struct Node {
        unsigned char letter;
        Node* firstChild;
        Node* nextSibling;
        MyArrayList<string> ids;
    };

    Node* root;

    Node* createNode(unsigned char letter) {
        Node* created = new Node();
        created->letter = letter;
        created->firstChild = nullptr;
        created->nextSibling = nullptr;
        return created;
    }

    Node* findChild(Node* parent, unsigned char letter) {
        Node* current = parent->firstChild;

        while (current != nullptr) {
            if (current->letter == letter) {
                return current;
            }

            current = current->nextSibling;
        }

        return nullptr;
    }

    Node* findOrCreateChild(Node* parent, unsigned char letter) {
        Node* child = findChild(parent, letter);

        if (child != nullptr) {
            return child;
        }

        child = createNode(letter);
        child->nextSibling = parent->firstChild;
        parent->firstChild = child;

        return child;
    }

    unsigned char lowerLetter(char letter) {
        if (letter >= 'A' && letter <= 'Z') {
            return (unsigned char)(letter - 'A' + 'a');
        }

        return (unsigned char)letter;
    }

    void collect(Node* node, MyArrayList<string>& result) {
        for (int i = 0; i < node->ids.size(); i++) {
            result.add(node->ids.get(i));
        }

        Node* child = node->firstChild;

        while (child != nullptr) {
            collect(child, result);
            child = child->nextSibling;
        }
    }

    void destroy(Node* node) {
        Node* child = node->firstChild;

        while (child != nullptr) {
            Node* nextChild = child->nextSibling;
            destroy(child);
            child = nextChild;
        }

        delete node;
    }

public:
    MyTrie() {
        root = createNode(0);
    }

    MyTrie(const MyTrie& other) = delete;

    MyTrie& operator=(const MyTrie& other) = delete;

    ~MyTrie() {
        destroy(root);
    }

    void insert(const string& word, const string& id) {
        if (word == "") {
            return;
        }

        Node* current = root;

        for (int i = 0; i < (int)word.size(); i++) {
            current = findOrCreateChild(current, lowerLetter(word[i]));
        }

        for (int i = 0; i < current->ids.size(); i++) {
            if (current->ids.get(i) == id) {
                return;
            }
        }

        current->ids.add(id);
    }

    MyArrayList<string> findByPrefix(const string& prefix) {
        MyArrayList<string> result;
        Node* current = root;

        for (int i = 0; i < (int)prefix.size(); i++) {
            current = findChild(current, lowerLetter(prefix[i]));

            if (current == nullptr) {
                return result;
            }
        }

        collect(current, result);

        return result;
    }

    void clear() {
        Node* child = root->firstChild;

        while (child != nullptr) {
            Node* nextChild = child->nextSibling;
            destroy(child);
            child = nextChild;
        }

        root->firstChild = nullptr;
    }
};

}

#endif
