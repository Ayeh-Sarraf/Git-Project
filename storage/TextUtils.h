#ifndef TEXTUTILS_H
#define TEXTUTILS_H

#include <string>
#include "../datastructures/MyArrayList.h"

using namespace std;
using namespace datastructures;

namespace storage {

class TextUtils {
public:
    static MyArrayList<string> splitLines(const string& text) {
        MyArrayList<string> lines;
        string current = "";

        for (int i = 0; i < (int)text.size(); i++) {
            char letter = text[i];

            if (letter == '\n') {
                lines.add(current);
                current = "";
            } else if (letter != '\r') {
                current = current + letter;
            }
        }

        if (current != "") {
            lines.add(current);
        }

        return lines;
    }
};

}

#endif
