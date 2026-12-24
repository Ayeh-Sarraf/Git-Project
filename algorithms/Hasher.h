#ifndef HASHER_H
#define HASHER_H

#include <string>
#include <openssl/evp.h>
#include "../datastructures/MyArrayList.h"
#include "../exceptions/VcsException.h"

using namespace std;
using namespace datastructures;
using namespace exceptions;

namespace algorithms {

    class Hasher {
    private:
        static string toHex(const unsigned char* digest, unsigned int length) {
            string letters = "0123456789abcdef";
            string result = "";

            for (unsigned int i = 0; i < length; i++) {
                result = result + letters[digest[i] / 16];
                result = result + letters[digest[i] % 16];
            }

            return result;
        }

        static string sha1(const string& data) {
            unsigned char digest[EVP_MAX_MD_SIZE];
            unsigned int length = 0;

            int ok = EVP_Digest(data.data(), data.size(), digest, &length, EVP_sha1(), nullptr);

            if (ok != 1) {
                throw VcsException("Hash calculation failed");
            }

            return toHex(digest, length);
        }

        static string hashObject(const string& type, const string& content) {
            string full = type + " " + to_string(content.size());
            full.push_back('\0');
            full = full + content;

            return sha1(full);
        }

    public:
        static string hashBlob(const string& content) {
            return hashObject("blob", content);
        }

        static string hashCommit(const string& parentHash,
                                 const MyArrayList<string>& paths,
                                 const MyArrayList<string>& fileHashes,
                                 const string& author,
                                 long long timestamp,
                                 const string& message) {
            string text = "parent " + parentHash + "\n";

            for (int i = 0; i < paths.size(); i++) {
                text = text + "file " + fileHashes.get(i) + " " + paths.get(i) + "\n";
            }

            text = text + "author " + author + "\n";
            text = text + "time " + to_string(timestamp) + "\n";
            text = text + "\n" + message;

            return hashObject("commit", text);
        }
    };

}

#endif