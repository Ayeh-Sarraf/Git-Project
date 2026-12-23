
#ifndef BST_H
#define BST_H

#include <string>
#include "MyArrayList.h"

using namespace std;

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

    int heightOf(Node* node) const {
        if (!node) {
            return 0;
        }

        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);

        return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }

    void collectKeys(Node* node, MyArrayList<string>& result) const {
        if (!node) {
            return;
        }

        collectKeys(node->left, result);
        result.add(node->key);
        collectKeys(node->right, result);
    }

    void collectValues(Node* node, MyArrayList<V>& result) const {
        if (!node) {
            return;
        }

        collectValues(node->left, result);
        result.add(node->value);
        collectValues(node->right, result);
    }

    void destroy(Node* node) {
        if (!node) {
            return;
        }

        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    Node* copyTree(Node* node) {
        if (!node) {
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
        if (!root) {
            root = createNode(key, value);
            count++;
            return;
        }

        Node* current = root;

        while (true) {
            if (key < current->key) {
                if (!current->left) {
                    current->left = createNode(key, value);
                    count++;
                    return;
                }

                current = current->left;
            } else if (key > current->key) {
                if (!current->right) {
                    current->right = createNode(key, value);
                    count++;
                    return;
                }

                current = current->right;
            } else {
                current->value = value;
                return;
            }
        }
    }

    V* find(const string& key) {
        Node* current = root;

        while (current) {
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

#endif
