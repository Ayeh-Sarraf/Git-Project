
#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include "MyArrayList.h"

using namespace std;

template <typename V>
class AVLTree {
private:
    struct Node {
        string key;
        V value;
        Node* left;
        Node* right;
        int height;
    };

    Node* root;
    int count;

    int heightOf(Node* node) const {
        return node ? node->height : 0;
    }

    void updateHeight(Node* node) {
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);

        node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }

    int balanceFactor(Node* node) const {
        return node ? heightOf(node->left) - heightOf(node->right) : 0;
    }

    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* middle = x->right;

        x->right = y;
        y->left = middle;

        updateHeight(y);
        updateHeight(x);

        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* middle = y->left;

        y->left = x;
        x->right = middle;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    Node* balance(Node* node) {
        updateHeight(node);
        int factor = balanceFactor(node);

        if (factor > 1) {
            if (balanceFactor(node->left) < 0) {
                node->left = rotateLeft(node->left);
            }

            return rotateRight(node);
        }

        if (factor < -1) {
            if (balanceFactor(node->right) > 0) {
                node->right = rotateRight(node->right);
            }

            return rotateLeft(node);
        }

        return node;
    }

    Node* insertNode(Node* node, const string& key, const V& value, bool& added) {
        if (!node) {
            Node* created = new Node();
            created->key = key;
            created->value = value;
            created->left = nullptr;
            created->right = nullptr;
            created->height = 1;

            added = true;
            return created;
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value, added);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value, added);
        } else {
            node->value = value;
            return node;
        }

        return balance(node);
    }

    Node* minNode(Node* node) {
        while (node->left) {
            node = node->left;
        }

        return node;
    }

    Node* removeNode(Node* node, const string& key, bool& removed) {
        if (!node) {
            return nullptr;
        }

        if (key < node->key) {
            node->left = removeNode(node->left, key, removed);
        } else if (key > node->key) {
            node->right = removeNode(node->right, key, removed);
        } else {
            removed = true;

            if (!node->left) {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }

            if (!node->right) {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }

            Node* smallest = minNode(node->right);
            string smallestKey = smallest->key;

            node->key = smallest->key;
            node->value = smallest->value;

            bool ignored = false;
            node->right = removeNode(node->right, smallestKey, ignored);
        }

        return balance(node);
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

        Node* created = new Node();
        created->key = node->key;
        created->value = node->value;
        created->height = node->height;
        created->left = copyTree(node->left);
        created->right = copyTree(node->right);

        return created;
    }

public:
    AVLTree() {
        root = nullptr;
        count = 0;
    }

    AVLTree(const AVLTree& other) {
        root = copyTree(other.root);
        count = other.count;
    }

    AVLTree& operator=(const AVLTree& other) {
        if (this == &other) {
            return *this;
        }

        destroy(root);
        root = copyTree(other.root);
        count = other.count;

        return *this;
    }

    ~AVLTree() {
        destroy(root);
    }

    void insert(const string& key, const V& value) {
        bool added = false;
        root = insertNode(root, key, value, added);

        if (added) {
            count++;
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

    bool remove(const string& key) {
        bool removed = false;
        root = removeNode(root, key, removed);

        if (removed) {
            count--;
        }

        return removed;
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
