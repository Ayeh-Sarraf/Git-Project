#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include "MyArrayList.h"

using namespace std;

namespace datastructures {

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
        if (node == nullptr) {
            return 0;
        }

        return node->height;
    }

    void updateHeight(Node* node) {
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);

        if (leftHeight > rightHeight) {
            node->height = leftHeight + 1;
        } else {
            node->height = rightHeight + 1;
        }
    }

    int balanceFactor(Node* node) const {
        if (node == nullptr) {
            return 0;
        }

        return heightOf(node->left) - heightOf(node->right);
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

    Node* insertNode(Node* node, const string& key, const V& value) {
        if (node == nullptr) {
            Node* created = new Node();
            created->key = key;
            created->value = value;
            created->left = nullptr;
            created->right = nullptr;
            created->height = 1;
            return created;
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value);
        } else {
            node->value = value;
            return node;
        }

        return balance(node);
    }

    Node* minNode(Node* node) {
        while (node->left != nullptr) {
            node = node->left;
        }

        return node;
    }

    Node* removeNode(Node* node, const string& key) {
        if (node == nullptr) {
            return nullptr;
        }

        if (key < node->key) {
            node->left = removeNode(node->left, key);
        } else if (key > node->key) {
            node->right = removeNode(node->right, key);
        } else {
            if (node->left == nullptr) {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }

            if (node->right == nullptr) {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }

            Node* smallest = minNode(node->right);
            string smallestKey = smallest->key;

            node->key = smallest->key;
            node->value = smallest->value;
            node->right = removeNode(node->right, smallestKey);
        }

        return balance(node);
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

    bool remove(const string& key) {
        if (!contains(key)) {
            return false;
        }

        root = removeNode(root, key);
        count--;

        return true;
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
