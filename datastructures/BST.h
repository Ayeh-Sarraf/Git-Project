#ifndef BST_H
#define BST_H

#include <string>
#include "MyArrayList.h"

using namespace std;

namespace datastructures {

template <typename V>
class BST {
private:
    struct Node {
        string key;
        V value;
        Node* left;
        Node* right;
    };

    Node* root;
    int count;

    Node* createNode(const string& key, const V& value) {
        Node* created = new Node();
        created->key = key;
        created->value = value;
        created->left = nullptr;
        created->right = nullptr;
        return created;
    }

    Node* insertNode(Node* node, const string& key, const V& value) {
        if (node == nullptr) {
            return createNode(key, value);
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value);
        } else {
            node->value = value;
        }

        return node;
    }

    int heightOf(Node* node) const {
        if (node == nullptr) {
            return 0;
        }

        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);

        if (leftHeight > rightHeight) {
            return leftHeight + 1;
        }

        return rightHeight + 1;
    }

    void collectKeys(Node* node, MyArrayList<string>& result) const {
        if (node == nullptr) {
            return;
        }

        collectKeys(node->left, result);
        result.add(node->key);
        collectKeys(node->right, result);
    }

    void collectValues(Node* node, MyArrayList<V>& result) const {
        if (node == nullptr) {
            return;
        }

        collectValues(node->left, result);
        result.add(node->value);
        collectValues(node->right, result);
    }

    void destroy(Node* node) {
        if (node == nullptr) {
            return;
        }

        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    Node* copyTree(Node* node) {
        if (node == nullptr) {
            return nullptr;
        }

        Node* created = createNode(node->key, node->value);
        created->left = copyTree(node->left);
        created->right = copyTree(node->right);

        return created;
    }

public:
    BST() {
        root = nullptr;
        count = 0;
    }

    BST(const BST& other) {
        root = copyTree(other.root);
        count = other.count;
    }

    BST& operator=(const BST& other) {
        if (this == &other) {
            return *this;
        }

        destroy(root);
        root = copyTree(other.root);
        count = other.count;

        return *this;
    }

    ~BST() {
        destroy(root);
    }

    void insert(const string& key, const V& value) {
        if (!contains(key)) {
            count++;
        }

        root = insertNode(root, key, value);
    }

    V* find(const string& key) {
        Node* current = root;

        while (current != nullptr) {
            if (key < current->key) {
                current = current->left;
            } else if (key > current->key) {
                current = current->right;
            } else {
                return &current->value;
            }
        }

        return nullptr;
    }

    bool contains(const string& key) {
        return find(key) != nullptr;
    }

    MyArrayList<string> keys() const {
        MyArrayList<string> result;
        collectKeys(root, result);
        return result;
    }

    MyArrayList<V> values() const {
        MyArrayList<V> result;
        collectValues(root, result);
        return result;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int getHeight() const {
        return heightOf(root);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }
};

}

#endif
