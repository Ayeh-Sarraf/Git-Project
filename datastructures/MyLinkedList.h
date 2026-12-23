
#ifndef MYLINKEDLIST_H
#define MYLINKEDLIST_H

#include "../exceptions/VcsException.h"

using namespace std;

template <typename T>
class MyLinkedList {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

private:
    Node* head;
    Node* tail;
    int count;

    Node* createNode(const T& value) {
        Node* created = new Node();
        created->value = value;
        created->prev = nullptr;
        created->next = nullptr;
        return created;
    }

    void copyFrom(const MyLinkedList& other) {
        Node* current = other.head;

        while (current) {
            addLast(current->value);
            current = current->next;
        }
    }

public:
    MyLinkedList() {
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    MyLinkedList(const MyLinkedList& other) {
        head = nullptr;
        tail = nullptr;
        count = 0;

        copyFrom(other);
    }

    MyLinkedList& operator=(const MyLinkedList& other) {
        if (this == &other) {
            return *this;
        }

        clear();
        copyFrom(other);

        return *this;
    }

    ~MyLinkedList() {
        clear();
    }

    void addLast(const T& value) {
        Node* created = createNode(value);

        if (!tail) {
            head = created;
            tail = created;
        } else {
            created->prev = tail;
            tail->next = created;
            tail = created;
        }

        count++;
    }

    void addFirst(const T& value) {
        Node* created = createNode(value);

        if (!head) {
            head = created;
            tail = created;
        } else {
            created->next = head;
            head->prev = created;
            head = created;
        }

        count++;
    }

    T removeLast() {
        if (!tail) {
            throw VcsException("List is empty");
        }

        Node* old = tail;
        T result = old->value;

        tail = old->prev;

        if (!tail) {
            head = nullptr;
        } else {
            tail->next = nullptr;
        }

        delete old;
        count--;

        return result;
    }

    T removeFirst() {
        if (!head) {
            throw VcsException("List is empty");
        }

        Node* old = head;
        T result = old->value;

        head = old->next;

        if (!head) {
            tail = nullptr;
        } else {
            head->prev = nullptr;
        }

        delete old;
        count--;

        return result;
    }

    T& getFirst() {
        if (!head) {
            throw VcsException("List is empty");
        }

        return head->value;
    }

    T& getLast() {
        if (!tail) {
            throw VcsException("List is empty");
        }

        return tail->value;
    }

    T& get(int index) {
        if (index < 0 || index >= count) {
            throw VcsException("Index out of range");
        }

        Node* current;

        if (index < count / 2) {
            current = head;

            for (int i = 0; i < index; i++) {
                current = current->next;
            }
        } else {
            current = tail;

            for (int i = count - 1; i > index; i--) {
                current = current->prev;
            }
        }

        return current->value;
    }

    Node* getHead() const {
        return head;
    }

    Node* getTail() const {
        return tail;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

    void clear() {
        Node* current = head;

        while (current) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }

        head = nullptr;
        tail = nullptr;
        count = 0;
    }
};

#endif
