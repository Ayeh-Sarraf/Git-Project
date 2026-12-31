#ifndef DEVTESTS_H
#define DEVTESTS_H

#include <iostream>
#include <string>
#include "../datastructures/MyArrayList.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/BST.h"
#include "../datastructures/MyLinkedList.h"
#include "../datastructures/MyHashMap.h"
#include "../datastructures/MyPriorityQueue.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/MyTrie.h"
#include "../exceptions/VcsException.h"
#include "../exceptions/StorageException.h"
#include "../algorithms/Hasher.h"
#include "../core/ChangeType.h"
#include "../core/TrackedFile.h"
#include "../core/Commit.h"
#include "../core/StagingArea.h"
#include "../storage/FileManager.h"

using namespace std;
using namespace datastructures;
using namespace exceptions;
using namespace algorithms;
using namespace core;
using namespace storage;

void printKeys(AVLTree<int>& tree) {
    MyArrayList<string> keys = tree.keys();
    for (int i = 0; i < keys.size(); i++) {
        cout << keys.get(i) << " ";
    }
    cout << endl;
}

void printForward(MyLinkedList<int>& list) {
    MyLinkedList<int>::Node* current = list.getHead();
    while (current != nullptr) {
        cout << current->value << " ";
        current = current->next;
    }
    cout << endl;
}

void printBackward(MyLinkedList<int>& list) {
    MyLinkedList<int>::Node* current = list.getTail();
    while (current != nullptr) {
        cout << current->value << " ";
        current = current->prev;
    }
    cout << endl;
}

void printLog(BranchTree& tree, const string& name) {
    MyArrayList<string> ids = tree.getLogIds(name);
    cout << name << ": ";
    for (int i = 0; i < ids.size(); i++) {
        cout << ids.get(i) << " ";
    }
    cout << endl;
}

void testArrayList() {
    MyArrayList<int> list;
    for (int i = 1; i <= 10; i++) {
        list.add(i * 10);
    }
    list.removeAt(0);
    list.set(1, 999);
    for (int i = 0; i < list.size(); i++) {
        cout << list.get(i) << " ";
    }
    cout << endl;
    try {
        list.get(50);
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }
}

void testAvl() {
    AVLTree<int> tree;
    for (int i = 1; i <= 15; i++) {
        string key = "f";
        if (i < 10) {
            key = key + "0";
        }
        key = key + to_string(i);
        tree.insert(key, i * 10);
    }
    cout << "size: " << tree.size() << endl;
    cout << "height: " << tree.getHeight() << endl;
    printKeys(tree);
    int* found = tree.find("f10");
    if (found != nullptr) {
        cout << "f10: " << *found << endl;
    }
    if (tree.find("zzz") == nullptr) {
        cout << "zzz: not found" << endl;
    }
    tree.remove("f05");
    cout << "size after remove: " << tree.size() << endl;
    cout << "contains f05: " << tree.contains("f05") << endl;
    tree.remove("f08");
    cout << "size: " << tree.size() << " height: " << tree.getHeight() << endl;
    printKeys(tree);
    AVLTree<int> copyTree = tree;
    copyTree.insert("f99", 1);
    cout << "original: " << tree.size() << " copy: " << copyTree.size() << endl;
}

void testBst() {
    BST<int> tree;
    tree.insert("m", 1);
    tree.insert("c", 2);
    tree.insert("x", 3);
    tree.insert("a", 4);
    tree.insert("e", 5);
    tree.insert("t", 6);
    tree.insert("z", 7);
    tree.insert("e", 50);
    cout << "size: " << tree.size() << endl;
    cout << "height: " << tree.getHeight() << endl;
    MyArrayList<string> keys = tree.keys();
    for (int i = 0; i < keys.size(); i++) {
        cout << keys.get(i) << " ";
    }
    cout << endl;
    int* found = tree.find("e");
    if (found != nullptr) {
        cout << "e: " << *found << endl;
    }
    if (tree.find("q") == nullptr) {
        cout << "q: not found" << endl;
    }
    BST<int> sortedTree;
    for (int i = 1; i <= 6; i++) {
        sortedTree.insert("d" + to_string(i), i);
    }
    cout << "degenerate height: " << sortedTree.getHeight() << endl;
    BST<int> copyTree = tree;
    copyTree.insert("b", 1);
    cout << "original: " << tree.size() << " copy: " << copyTree.size() << endl;
}

void testLinkedList() {
    MyLinkedList<int> list;
    for (int i = 1; i <= 5; i++) {
        list.addLast(i);
    }
    list.addFirst(0);
    printForward(list);
    printBackward(list);
    cout << "size: " << list.size() << endl;
    cout << "get(2): " << list.get(2) << endl;
    cout << "get(5): " << list.get(5) << endl;
    cout << "removed last: " << list.removeLast() << endl;
    cout << "removed first: " << list.removeFirst() << endl;
    cout << "size: " << list.size() << endl;
    printForward(list);
    MyLinkedList<int> copyList = list;
    copyList.addLast(99);
    cout << "original: " << list.size() << " copy: " << copyList.size() << endl;
    list.clear();
    try {
        list.removeLast();
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }
}

void testHashMap() {
    MyHashMap<int> table;
    for (int i = 1; i <= 20; i++) {
        table.put("key" + to_string(i), i);
    }
    cout << "size: " << table.size() << " capacity: " << table.getCapacity() << endl;
    int* found = table.find("key7");
    if (found != nullptr) {
        cout << "key7: " << *found << endl;
    }
    table.put("key7", 700);
    cout << "size: " << table.size() << " key7: " << *table.find("key7") << endl;
    cout << "removed key3: " << table.remove("key3") << endl;
    cout << "contains key3: " << table.contains("key3") << endl;
    cout << "size: " << table.size() << endl;
    cout << "removed nothing: " << table.remove("nothing") << endl;
    cout << "keys: " << table.keys().size() << endl;
    MyHashMap<int> copyTable = table;
    copyTable.put("new", 1);
    cout << "original: " << table.size() << " copy: " << copyTable.size() << endl;
    MyHashMap<string> refs;
    refs.put("main", "3f2a9c1");
    cout << "main -> " << *refs.find("main") << endl;
}

void testPriorityQueue() {
    MyPriorityQueue<string> queue;
    queue.push("a", 2, 100);
    queue.push("b", 5, 50);
    queue.push("c", 5, 200);
    queue.push("d", 1, 10);
    queue.push("e", 2, 300);
    cout << "size: " << queue.size() << endl;
    cout << "top: " << queue.peek() << endl;
    while (!queue.isEmpty()) {
        cout << queue.pop() << " ";
    }
    cout << endl;
    try {
        queue.pop();
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }
    MyPriorityQueue<int> numbers;
    int values[5] = {3, 9, 1, 7, 5};
    for (int i = 0; i < 5; i++) {
        numbers.push(values[i], values[i], 0);
    }
    while (!numbers.isEmpty()) {
        cout << numbers.pop() << " ";
    }
    cout << endl;
}

void testBranchTree() {
    BranchTree tree;
    tree.addRoot("main");
    tree.addCommit("main", "c1");
    tree.addCommit("main", "c2");
    tree.addBranch("feature", "main", "c2");
    tree.addCommit("feature", "f1");
    tree.addCommit("main", "c3");
    tree.addBranch("child", "feature", "f1");
    tree.addBranch("child2", "child", "f1");
    tree.addCommit("child2", "x1");
    MyArrayList<string> names = tree.getNames();
    cout << "branches: ";
    for (int i = 0; i < names.size(); i++) {
        cout << names.get(i) << " ";
    }
    cout << endl;
    printLog(tree, "main");
    printLog(tree, "feature");
    printLog(tree, "child");
    printLog(tree, "child2");
    cout << "head of child: " << tree.getHeadCommit("child") << endl;
    cout << "head of main: " << tree.getHeadCommit("main") << endl;
    try {
        tree.addBranch("feature", "main", "c3");
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }
    try {
        tree.getHeadCommit("nope");
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }
}

void testHasher() {
    cout << Hasher::hashBlob("hello\n") << endl;
    cout << Hasher::hashBlob("") << endl;
    cout << Hasher::hashBlob("hello world") << endl;
    cout << (Hasher::hashBlob("abc") == Hasher::hashBlob("abc")) << endl;
    cout << (Hasher::hashBlob("abc") == Hasher::hashBlob("abd")) << endl;

    MyArrayList<string> paths;
    MyArrayList<string> hashes;
    paths.add("a.txt");
    hashes.add(Hasher::hashBlob("one"));
    paths.add("b.txt");
    hashes.add(Hasher::hashBlob("two"));

    string first = Hasher::hashCommit("", paths, hashes, "Ali", 1000, "add notes");
    string second = Hasher::hashCommit("", paths, hashes, "Ali", 1001, "add notes");
    cout << first << endl;
    cout << (first == second) << endl;
    cout << first.size() << endl;
}

void testCore() {
    Commit commit("", "Ali", 1000, "add notes");
    commit.addFile(TrackedFile("src/b.txt", Hasher::hashBlob("two"), "c1"));
    commit.addFile(TrackedFile("a.txt", Hasher::hashBlob("one"), "c1"));
    commit.addFile(TrackedFile("src/b.txt", Hasher::hashBlob("two!"), "c1"));

    cout << "files: " << commit.getFileCount() << endl;
    cout << "has parent: " << commit.hasParent() << endl;

    MyArrayList<string> paths = commit.getFiles().keys();
    MyArrayList<TrackedFile> files = commit.getFiles().values();
    MyArrayList<string> hashes;
    for (int i = 0; i < files.size(); i++) {
        hashes.add(files.get(i).getHash());
        cout << paths.get(i) << " " << files.get(i).getSourceCommitId() << endl;
    }

    string id = Hasher::hashCommit(commit.getParentHash(), paths, hashes, commit.getAuthor(), commit.getTimestamp(), commit.getMessage());
    commit.setId(id);
    cout << "id: " << commit.getId().size() << endl;

    BST<Commit> allCommits;
    allCommits.insert(commit.getId(), commit);
    Commit* found = allCommits.find(id);
    if (found != nullptr) {
        cout << found->getMessage() << " by " << found->getAuthor() << endl;
        cout << "files in found: " << found->getFileCount() << endl;
        TrackedFile* file = found->findFile("a.txt");
        if (file != nullptr) {
            cout << "a.txt hash: " << file->getHash() << endl;
        }
        if (found->findFile("zzz.txt") == nullptr) {
            cout << "zzz.txt: not found" << endl;
        }
    }

    StagingArea staging;
    staging.put("b.txt", ADDED, "h1");
    staging.put("a.txt", MODIFIED, "h2");
    staging.put("c.txt", DELETED, "");
    staging.put("b.txt", MODIFIED, "h3");
    cout << "staged: " << staging.size() << endl;
    MyArrayList<StagedEntry> entries = staging.getEntries();
    for (int i = 0; i < entries.size(); i++) {
        cout << entries.get(i).getPath() << " " << entries.get(i).getChangeType() << endl;
    }
    cout << "removed c.txt: " << staging.remove("c.txt") << endl;
    cout << "contains c.txt: " << staging.contains("c.txt") << endl;
    staging.clear();
    cout << "empty: " << staging.isEmpty() << endl;
}

void testStorage() {
    FileManager manager("test_area");
    manager.deleteDirectory("");

    manager.writeFile("a.txt", "hello\n");
    manager.writeFile("src/deep/b.txt", "two");
    manager.writeFile("empty.txt", "");
    manager.writeFile(".mygit/HEAD", "ref: main");

    cout << "exists a.txt: " << manager.exists("a.txt") << endl;
    cout << "exists nope.txt: " << manager.exists("nope.txt") << endl;
    cout << "size a.txt: " << manager.readFile("a.txt").size() << endl;
    cout << "size empty.txt: " << manager.readFile("empty.txt").size() << endl;
    cout << "hash: " << Hasher::hashBlob(manager.readFile("a.txt")) << endl;

    MyArrayList<string> found = manager.listFiles();
    AVLTree<int> sorted;
    for (int i = 0; i < found.size(); i++) {
        sorted.insert(found.get(i), i);
    }
    MyArrayList<string> names = sorted.keys();
    cout << "files: " << names.size() << endl;
    for (int i = 0; i < names.size(); i++) {
        cout << names.get(i) << endl;
    }

    manager.copyFile("a.txt", "copy/a2.txt");
    cout << "copy exists: " << manager.exists("copy/a2.txt") << endl;
    cout << "copy same: " << (manager.readFile("copy/a2.txt") == manager.readFile("a.txt")) << endl;

    cout << "deleted b.txt: " << manager.deleteFile("src/deep/b.txt") << endl;
    cout << "deleted again: " << manager.deleteFile("src/deep/b.txt") << endl;
    manager.removeEmptyParents("src/deep/b.txt");
    cout << "src exists: " << manager.exists("src") << endl;

    try {
        manager.readFile("missing.txt");
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
    }

    manager.deleteDirectory("");
    cout << "cleaned: " << !manager.exists("") << endl;
}

void testTrie() {
    MyTrie trie;
    trie.insert("notes", "c1");
    trie.insert("Notebook", "c2");
    trie.insert("note", "c1");
    trie.insert("feature", "c3");
    trie.insert("fix", "c4");
    trie.insert("notes", "c1");

    MyArrayList<string> found = trie.findByPrefix("NOTE");
    cout << "note*: " << found.size() << endl;

    AVLTree<int> unique;
    for (int i = 0; i < found.size(); i++) {
        unique.insert(found.get(i), 0);
    }
    MyArrayList<string> ids = unique.keys();
    for (int i = 0; i < ids.size(); i++) {
        cout << ids.get(i) << " ";
    }
    cout << endl;

    cout << "f*: " << trie.findByPrefix("f").size() << endl;
    cout << "fe*: " << trie.findByPrefix("fe").size() << endl;
    cout << "x*: " << trie.findByPrefix("x").size() << endl;
    cout << "all: " << trie.findByPrefix("").size() << endl;
    trie.clear();
    cout << "after clear: " << trie.findByPrefix("n").size() << endl;
}

void runDevTests() {
    cout << "--- array list ---" << endl;
    testArrayList();
    cout << "--- avl ---" << endl;
    testAvl();
    cout << "--- bst ---" << endl;
    testBst();
    cout << "--- linked list ---" << endl;
    testLinkedList();
    cout << "--- hash map ---" << endl;
    testHashMap();
    cout << "--- priority queue ---" << endl;
    testPriorityQueue();
    cout << "--- branch tree ---" << endl;
    testBranchTree();
    cout << "--- trie ---" << endl;
    testTrie();
    cout << "--- hasher ---" << endl;
    testHasher();
    cout << "--- core ---" << endl;
    testCore();
    cout << "--- storage ---" << endl;
    testStorage();
}

#endif
