#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <iostream>
#include <string>
#include "../service/RepositoryService.h"
#include "../exceptions/InputException.h"
#include "../exceptions/VcsException.h"

using namespace std;
using namespace service;
using namespace exceptions;

namespace view {

class ConsoleView {
private:
    static const int MAX_PARTS = 20;

    RepositoryService& repositoryService;

    int splitCommand(const string& line, string parts[]) {
        int count = 0;
        string current = "";
        bool inQuotes = false;
        bool hasToken = false;

        for (int i = 0; i < (int)line.size(); i++) {
            char letter = line[i];

            if (letter == '"') {
                inQuotes = !inQuotes;
                hasToken = true;
            } else if ((letter == ' ' || letter == '\t') && !inQuotes) {
                if (hasToken) {
                    if (count == MAX_PARTS) {
                        throw InputException("Too many arguments");
                    }

                    parts[count] = current;
                    count++;
                    current = "";
                    hasToken = false;
                }
            } else {
                current = current + letter;
                hasToken = true;
            }
        }

        if (inQuotes) {
            throw InputException("Missing closing quote");
        }

        if (hasToken) {
            if (count == MAX_PARTS) {
                throw InputException("Too many arguments");
            }

            parts[count] = current;
            count++;
        }

        return count;
    }

    void showHelp() {
        cout << "Commands:" << endl;
        cout << "  git init" << endl;
        cout << "  git register <name> <email>" << endl;
        cout << "  help" << endl;
        cout << "  exit" << endl;
    }

    void execute(string parts[], int count) {
        if (count == 0) {
            return;
        }

        if (parts[0] == "help") {
            showHelp();
            return;
        }

        if (parts[0] != "git") {
            throw InputException("Unknown command: " + parts[0] + ". Type help");
        }

        if (count < 2) {
            throw InputException("Missing git command. Type help");
        }

        string command = parts[1];

        if (command == "init") {
            cout << repositoryService.initRepository() << endl;
            return;
        }

        repositoryService.requireInitialized();

        if (command == "register") {
            if (count != 4) {
                throw InputException("Usage: git register <name> <email>");
            }

            cout << repositoryService.registerUser(parts[2], parts[3]) << endl;
        } else {
            throw InputException("Unknown git command: " + command);
        }
    }

public:
    ConsoleView(RepositoryService& service) : repositoryService(service) {
    }

    void run() {
        string line;

        while (true) {
            cout << "> ";

            if (!getline(cin, line)) {
                break;
            }

            try {
                string parts[MAX_PARTS];
                int count = splitCommand(line, parts);

                if (count == 1 && parts[0] == "exit") {
                    break;
                }

                execute(parts, count);
            } catch (VcsException& e) {
                cout << "Error: " << e.what() << endl;
            } catch (exception& e) {
                cout << "Unexpected error: " << e.what() << endl;
            }
        }
    }
};

}

#endif
