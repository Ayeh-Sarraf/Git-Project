#ifndef MYHASHMAP_H
#define MYHASHMAP_H

#include <string>
#include "MyArrayList.h"

using namespace std;

namespace datastructures {

template <typename V>
class MyHashMap {
private:
    struct Node {
        string key;
        V value;
        Node* next;
    };

    Node** buckets;
    int capacity;
    int count;

    void init(int newCapacity) {
        capacity = newCapacity;
        count = 0;
        buckets = new Node*[capacity];

        for (int i = 0; i < capacity; i++) {
            buckets[i] = nullptr;
        }
    }

    int hashOf(const string& key) const {
        long long hash = 0;

        for (int i = 0; i < (int)key.size(); i++) {
            hash = (hash * 31 + (unsigned char)key[i]) % 1000003;
        }

        return (int)(hash % capacity);
    }

    void resize() {
        int oldCapacity = capacity;
        Node** oldBuckets = buckets;

        init(capacity * 2);

        for (int i = 0; i < oldCapacity; i++) {
            Node* current = oldBuckets[i];

            while (current != nullptr) {
                Node* nextNode = current->next;
                put(current->key, current->value);
                delete current;
                current = nextNode;
            }
        }

        delete[] oldBuckets;
    }

    void destroy() {
        for (int i = 0; i < capacity; i++) {
            Node* current = buckets[i];

            while (current != nullptr) {
                Node* nextNode = current->next;
                delete current;
                current = nextNode;
            }
        }

        delete[] buckets;
    }

    void copyFrom(const MyHashMap& other) {
        for (int i = 0; i < other.capacity; i++) {
            Node* current = other.buckets[i];

            while (current != nullptr) {
                put(current->key, current->value);
                current = current->next;
            }
        }
    }

public:
    MyHashMap() {
        init(8);
    }

    MyHashMap(const MyHashMap& other) {
        init(other.capacity);
        copyFrom(other);
    }

    MyHashMap& operator=(const MyHashMap& other) {
        if (this == &other) {
            return *this;
        }

        destroy();
        init(other.capacity);
        copyFrom(other);

        return *this;
    }

    ~MyHashMap() {
        destroy();
    }

    void put(const string& key, const V& value) {
        int index = hashOf(key);
        Node* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                current->value = value;
                return;
            }

            current = current->next;
        }

        if (count * 4 >= capacity * 3) {
            resize();
            index = hashOf(key);
        }

        Node* created = new Node();
        created->key = key;
        created->value = value;
        created->next = buckets[index];

        buckets[index] = created;
        count++;
    }

    V* find(const string& key) {
        int index = hashOf(key);
        Node* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                return &current->value;
            }

            current = current->next;
        }

        return nullptr;
    }

    bool contains(const string& key) {
        return find(key) != nullptr;
    }

    bool remove(const string& key) {
        int index = hashOf(key);
        Node* current = buckets[index];
        Node* previous = nullptr;

        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) {
                    buckets[index] = current->next;
                } else {
                    previous->next = current->next;
                }

                delete current;
                count--;

                return true;
            }

            previous = current;
            current = current->next;
        }

        return false;
    }

    MyArrayList<string> keys() const {
        MyArrayList<string> result;

        for (int i = 0; i < capacity; i++) {
            Node* current = buckets[i];

            while (current != nullptr) {
                result.add(current->key);
                current = current->next;
            }
        }

        return result;
    }

    int size() const {
        return count;
    }

    int getCapacity() const {
        return capacity;
    }

    bool isEmpty() const {
        return count == 0;
    }

    void clear() {
        destroy();
        init(8);
    }
};

}

#endif
