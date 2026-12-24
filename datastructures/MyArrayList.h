#ifndef MYARRAYLIST_H
#define MYARRAYLIST_H

#include "../exceptions/VcsException.h"

using namespace std;
using namespace exceptions;

namespace datastructures {

template <typename T>
class MyArrayList {
private:
    T* data;
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];

        for (int i = 0; i < count; i++) {
            newData[i] = data[i];
        }

        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

    void copyFrom(const MyArrayList& other) {
        for (int i = 0; i < other.count; i++) {
            data[i] = other.data[i];
        }
    }

public:
    MyArrayList() {
        capacity = 4;
        count = 0;
        data = new T[capacity];
    }

    MyArrayList(const MyArrayList& other) {
        capacity = other.capacity;
        count = other.count;
        data = new T[capacity];

        copyFrom(other);
    }

    MyArrayList& operator=(const MyArrayList& other) {
        if (this == &other) {
            return *this;
        }

        delete[] data;

        capacity = other.capacity;
        count = other.count;
        data = new T[capacity];

        copyFrom(other);

        return *this;
    }

    ~MyArrayList() {
        delete[] data;
    }

    void add(const T& value) {
        if (count == capacity) {
            grow();
        }

        data[count] = value;
        count++;
    }

    T& get(int index) {
        if (index < 0 || index >= count) {
            throw VcsException("Index out of range");
        }

        return data[index];
    }

    const T& get(int index) const {
        if (index < 0 || index >= count) {
            throw VcsException("Index out of range");
        }

        return data[index];
    }

    void set(int index, const T& value) {
        if (index < 0 || index >= count) {
            throw VcsException("Index out of range");
        }

        data[index] = value;
    }

    void removeAt(int index) {
        if (index < 0 || index >= count) {
            throw VcsException("Index out of range");
        }

        for (int i = index; i < count - 1; i++) {
            data[i] = data[i + 1];
        }

        count--;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

    void clear() {
        count = 0;
    }
};

}

#endif
