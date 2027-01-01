#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include "../datastructures/MyArrayList.h"
#include "../exceptions/StorageException.h"

using namespace std;
using namespace datastructures;
using namespace exceptions;

namespace storage {

class FileManager {
private:
    string root;

    string fullPath(const string& relativePath) const {
        return root + "/" + relativePath;
    }

public:
    FileManager(const string& rootPath) {
        root = rootPath;

        while (root.size() > 1 && (root.back() == '/' || root.back() == '\\')) {
            root.pop_back();
        }
    }

    string getRoot() const {
        return root;
    }

    void setRoot(const string& rootPath) {
        root = rootPath;

        while (root.size() > 1 && (root.back() == '/' || root.back() == '\\')) {
            root.pop_back();
        }
    }

    string resolvePath(const string& text) const {
        filesystem::path path(text);

        if (!path.is_absolute()) {
            path = filesystem::path(root) / path;
        }

        string result = filesystem::absolute(path).lexically_normal().generic_string();

        while (result.size() > 1 && result.back() == '/') {
            result.pop_back();
        }

        return result;
    }

    bool isEmptyDirectory() const {
        try {
            return filesystem::is_directory(root) && filesystem::is_empty(root);
        } catch (filesystem::filesystem_error& e) {
            return false;
        }
    }

    bool exists(const string& relativePath) const {
        try {
            return filesystem::exists(fullPath(relativePath));
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot access: " + relativePath);
        }
    }

    bool isFile(const string& relativePath) const {
        try {
            return filesystem::is_regular_file(fullPath(relativePath));
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot access: " + relativePath);
        }
    }

    string readFile(const string& relativePath) const {
        ifstream file(fullPath(relativePath), ios::binary);

        if (!file) {
            throw StorageException("Cannot open file: " + relativePath);
        }

        stringstream buffer;
        buffer << file.rdbuf();

        return buffer.str();
    }

    void writeFile(const string& relativePath, const string& content) const {
        try {
            filesystem::path path(fullPath(relativePath));

            if (path.has_parent_path()) {
                filesystem::create_directories(path.parent_path());
            }

            if (filesystem::is_directory(path) && listFilesRecursive(relativePath).isEmpty()) {
                filesystem::remove_all(path);
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot create folder for: " + relativePath);
        }

        ofstream file(fullPath(relativePath), ios::binary);

        if (!file) {
            throw StorageException("Cannot write file: " + relativePath);
        }

        file << content;
    }

    void createDirectory(const string& relativePath) const {
        try {
            filesystem::create_directories(fullPath(relativePath));
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot create folder: " + relativePath);
        }
    }

    bool deleteFile(const string& relativePath) const {
        try {
            return filesystem::remove(fullPath(relativePath));
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot delete file: " + relativePath);
        }
    }

    void deleteDirectory(const string& relativePath) const {
        try {
            filesystem::remove_all(fullPath(relativePath));
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot delete folder: " + relativePath);
        }
    }

    void copyFile(const string& fromPath, const string& toPath) const {
        try {
            filesystem::path target(fullPath(toPath));

            if (target.has_parent_path()) {
                filesystem::create_directories(target.parent_path());
            }

            filesystem::copy_file(fullPath(fromPath), target, filesystem::copy_options::overwrite_existing);
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot copy file: " + fromPath);
        }
    }

    void removeEmptyParents(const string& relativePath, const string& stopFolder = "") const {
        try {
            filesystem::path stopPath(root);

            if (stopFolder != "") {
                stopPath = filesystem::path(fullPath(stopFolder));
            }

            filesystem::path current = filesystem::path(fullPath(relativePath)).parent_path();

            while (current != stopPath && filesystem::exists(current) && filesystem::is_empty(current)) {
                filesystem::remove(current);
                current = current.parent_path();
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot clean empty folders of: " + relativePath);
        }
    }

    MyArrayList<string> listFileNames(const string& relativeFolder) const {
        MyArrayList<string> result;

        try {
            filesystem::path folder(fullPath(relativeFolder));

            if (!filesystem::exists(folder)) {
                return result;
            }

            for (const auto& entry : filesystem::directory_iterator(folder)) {
                if (entry.is_regular_file()) {
                    result.add(entry.path().filename().string());
                }
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot list folder: " + relativeFolder);
        }

        return result;
    }

    MyArrayList<string> listFolderNames(const string& relativeFolder) const {
        MyArrayList<string> result;

        try {
            filesystem::path folder(fullPath(relativeFolder));

            if (!filesystem::exists(folder)) {
                return result;
            }

            for (const auto& entry : filesystem::directory_iterator(folder)) {
                if (entry.is_directory()) {
                    result.add(entry.path().filename().string());
                }
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot list folder: " + relativeFolder);
        }

        return result;
    }

    MyArrayList<string> listFilesRecursive(const string& relativeFolder) const {
        MyArrayList<string> result;

        try {
            filesystem::path folder(fullPath(relativeFolder));

            if (!filesystem::exists(folder)) {
                return result;
            }

            for (const auto& entry : filesystem::recursive_directory_iterator(folder)) {
                if (entry.is_regular_file()) {
                    result.add(filesystem::relative(entry.path(), folder).generic_string());
                }
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot list folder: " + relativeFolder);
        }

        return result;
    }

    MyArrayList<string> listFiles() const {
        MyArrayList<string> result;

        try {
            filesystem::path rootPath(root);

            for (const auto& entry : filesystem::recursive_directory_iterator(rootPath)) {
                if (!entry.is_regular_file()) {
                    continue;
                }

                string relative = filesystem::relative(entry.path(), rootPath).generic_string();

                if (relative == ".mygit" || relative.rfind(".mygit/", 0) == 0) {
                    continue;
                }

                result.add(relative);
            }
        } catch (filesystem::filesystem_error& e) {
            throw StorageException("Cannot list files of the working area");
        }

        return result;
    }
};

}

#endif
