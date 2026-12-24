#ifndef MYPRIORITYQUEUE_H
#define MYPRIORITYQUEUE_H

#include "MyArrayList.h"
#include "../exceptions/VcsException.h"

using namespace std;
using namespace exceptions;

namespace datastructures {

template <typename V>
class MyPriorityQueue {
private:
    struct Item {
        V value;
        long long first;
        long long second;
    };

    MyArrayList<Item> items;

    bool isBigger(const Item& a, const Item& b) const {
        if (a.first != b.first) {
            return a.first > b.first;
        }

        return a.second > b.second;
    }

    void swapItems(int i, int j) {
        Item temp = items.get(i);
        items.set(i, items.get(j));
        items.set(j, temp);
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (!isBigger(items.get(index), items.get(parent))) {
                break;
            }

            swapItems(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        int total = items.size();

        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int biggest = index;

            if (left < total && isBigger(items.get(left), items.get(biggest))) {
                biggest = left;
            }

            if (right < total && isBigger(items.get(right), items.get(biggest))) {
                biggest = right;
            }

            if (biggest == index) {
                break;
            }

            swapItems(index, biggest);
            index = biggest;
        }
    }

public:
    void push(const V& value, long long first, long long second) {
        Item item;
        item.value = value;
        item.first = first;
        item.second = second;

        items.add(item);
        siftUp(items.size() - 1);
    }

    V pop() {
        if (items.isEmpty()) {
            throw VcsException("Queue is empty");
        }

        V result = items.get(0).value;
        int lastIndex = items.size() - 1;

        items.set(0, items.get(lastIndex));
        items.removeAt(lastIndex);

        if (!items.isEmpty()) {
            siftDown(0);
        }

        return result;
    }

    V& peek() {
        if (items.isEmpty()) {
            throw VcsException("Queue is empty");
        }

        return items.get(0).value;
    }

    int size() const {
        return items.size();
    }

    bool isEmpty() const {
        return items.isEmpty();
    }

    void clear() {
        items.clear();
    }
};

}

#endif
