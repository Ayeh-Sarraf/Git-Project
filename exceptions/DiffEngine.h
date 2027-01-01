#ifndef DIFFENGINE_H
#define DIFFENGINE_H

#include <string>

using namespace std;

namespace algorithms {

class DiffEngine {
private:
    static string withLineEnd(const string& text) {
        if (text == "") {
            return text;
        }

        if (text.back() == '\n') {
            return text;
        }

        return text + "\n";
    }

public:
    static string conflictText(const string& ours, const string& theirs) {
        string result = "<<<<<<< ours\n";
        result = result + withLineEnd(ours);
        result = result + "=======\n";
        result = result + withLineEnd(theirs);
        result = result + ">>>>>>> theirs\n";

        return result;
    }
};

}

#endif
