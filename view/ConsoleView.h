#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <iostream>
#include <string>
#include "../service/RepositoryService.h"
#include "../service/WorkspaceService.h"
#include "../service/CommitService.h"
#include "../service/HistoryService.h"
#include "../service/BranchService.h"
#include "../service/MergeService.h"
#include "../service/RevertService.h"
#include "../service/RemoteService.h"
#include "../service/PullRequestService.h"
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
    WorkspaceService& workspaceService;
    CommitService& commitService;
    HistoryService& historyService;
    BranchService& branchService;
    MergeService& mergeService;
    RevertService& revertService;
    RemoteService& remoteService;
    PullRequestService& pullRequestService;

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
        cout << "  git add <path | .>" << endl;
        cout << "  git rm <file_path>" << endl;
        cout << "  git ls-files" << endl;
        cout << "  git status" << endl;
        cout << "  git commit -m \"<message>\"" << endl;
        cout << "  git restore [--staged] <file_path>" << endl;
        cout << "  git branch [<branch_name>]" << endl;
        cout << "  git checkout <branch_name | commit_id>" << endl;
        cout << "  git merge <source_branch>" << endl;
        cout << "  git merge --abort" << endl;
        cout << "  git conflict resolve <file_path> -use <ours | theirs | manual>" << endl;
        cout << "  git revert <commit_id>" << endl;
        cout << "  git remote <remote_path>" << endl;
        cout << "  git clone <remote_path> <local_path>" << endl;
        cout << "  git push <branch_name>" << endl;
        cout << "  git pull <branch_name>" << endl;
        cout << "  git pull-request <source> <target> -m \"<title>\"" << endl;
        cout << "  git pull-request -list | -reject <id> | -accept <id>" << endl;
        cout << "  git search-prefix \"<prefix>\"" << endl;
        cout << "  git log" << endl;
        cout << "  git show <commit_id>" << endl;
        cout << "  git search \"<keyword>\"" << endl;
        cout << "  help" << endl;
        cout << "  exit" << endl;
    }

    bool isOption(const string& text, const string& name) {
        return text == "-" + name || text == "--" + name;
    }

    int parseId(const string& text) {
        try {
            return stoi(text);
        } catch (exception& e) {
            throw InputException("Invalid pull request id: " + text);
        }
    }

    void executePullRequest(string parts[], int count) {
        if (count == 3 && isOption(parts[2], "list")) {
            cout << pullRequestService.list() << endl;
        } else if (count == 4 && isOption(parts[2], "reject")) {
            cout << pullRequestService.reject(parseId(parts[3])) << endl;
        } else if (count == 4 && isOption(parts[2], "accept")) {
            cout << pullRequestService.accept(parseId(parts[3])) << endl;
        } else if (count == 6 && parts[4] == "-m") {
            cout << pullRequestService.create(parts[2], parts[3], parts[5]) << endl;
        } else {
            throw InputException("Usage: git pull-request <source> <target> -m \"<title>\" | -list | -reject <id> | -accept <id>");
        }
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

        if (command == "clone") {
            if (count != 4) {
                throw InputException("Usage: git clone <remote_path> <local_path>");
            }

            cout << remoteService.cloneRepository(parts[2], parts[3]) << endl;
            return;
        }

        repositoryService.requireInitialized();

        if (command == "register") {
            if (count != 4) {
                throw InputException("Usage: git register <name> <email>");
            }

            cout << repositoryService.registerUser(parts[2], parts[3]) << endl;
        } else if (command == "add") {
            if (count != 3) {
                throw InputException("Usage: git add <path | .>");
            }

            cout << workspaceService.add(parts[2]) << endl;
        } else if (command == "rm") {
            if (count != 3) {
                throw InputException("Usage: git rm <file_path>");
            }

            cout << workspaceService.removeFile(parts[2]) << endl;
        } else if (command == "ls-files") {
            if (count != 2) {
                throw InputException("Usage: git ls-files");
            }

            cout << workspaceService.listTrackedFiles() << endl;
        } else if (command == "status") {
            if (count != 2) {
                throw InputException("Usage: git status");
            }

            cout << workspaceService.status() << endl;
        } else if (command == "commit") {
            if (count != 4 || parts[2] != "-m") {
                throw InputException("Usage: git commit -m \"<message>\"");
            }

            cout << commitService.commit(parts[3]) << endl;
        } else if (command == "restore") {
            if (count == 3) {
                cout << workspaceService.restoreFile(parts[2], false) << endl;
            } else if (count == 4 && (parts[2] == "--staged" || parts[2] == "-staged")) {
                cout << workspaceService.restoreFile(parts[3], true) << endl;
            } else {
                throw InputException("Usage: git restore [--staged] <file_path>");
            }
        } else if (command == "branch") {
            if (count == 2) {
                cout << branchService.listBranches() << endl;
            } else if (count == 3) {
                cout << branchService.createBranch(parts[2]) << endl;
            } else {
                throw InputException("Usage: git branch [<branch_name>]");
            }
        } else if (command == "checkout") {
            if (count != 3) {
                throw InputException("Usage: git checkout <branch_name | commit_id>");
            }

            cout << branchService.checkout(parts[2]) << endl;
        } else if (command == "merge") {
            if (count == 3 && (parts[2] == "--abort" || parts[2] == "-abort")) {
                cout << mergeService.abortMerge() << endl;
            } else if (count == 3) {
                cout << mergeService.merge(parts[2]) << endl;
            } else {
                throw InputException("Usage: git merge <source_branch> | git merge --abort");
            }
        } else if (command == "conflict") {
            if (count != 6 || parts[2] != "resolve" || (parts[4] != "-use" && parts[4] != "--use")) {
                throw InputException("Usage: git conflict resolve <file_path> -use <ours | theirs | manual>");
            }

            cout << mergeService.resolveConflict(parts[3], parts[5]) << endl;
        } else if (command == "revert") {
            if (count != 3) {
                throw InputException("Usage: git revert <commit_id>");
            }

            cout << revertService.revert(parts[2]) << endl;
        } else if (command == "remote") {
            if (count != 3) {
                throw InputException("Usage: git remote <remote_path>");
            }

            cout << remoteService.setRemote(parts[2]) << endl;
        } else if (command == "push") {
            if (count != 3) {
                throw InputException("Usage: git push <branch_name>");
            }

            cout << remoteService.push(parts[2]) << endl;
        } else if (command == "pull") {
            if (count != 3) {
                throw InputException("Usage: git pull <branch_name>");
            }

            cout << remoteService.pull(parts[2]) << endl;
        } else if (command == "pull-request") {
            executePullRequest(parts, count);
        } else if (command == "log") {
            if (count != 2) {
                throw InputException("Usage: git log");
            }

            cout << historyService.log() << endl;
        } else if (command == "show") {
            if (count != 3) {
                throw InputException("Usage: git show <commit_id>");
            }

            cout << historyService.show(parts[2]) << endl;
        } else if (command == "search-prefix") {
            if (count != 3) {
                throw InputException("Usage: git search-prefix \"<prefix>\"");
            }

            cout << historyService.searchPrefix(parts[2]) << endl;
        } else if (command == "search") {
            if (count != 3) {
                throw InputException("Usage: git search \"<keyword>\"");
            }

            cout << historyService.search(parts[2]) << endl;
        } else {
            throw InputException("Unknown git command: " + command);
        }
    }

public:
    ConsoleView(RepositoryService& repoService, WorkspaceService& workService, CommitService& comService,
                HistoryService& histService, BranchService& brService,
                MergeService& mrgService, RevertService& revService,
                RemoteService& remService, PullRequestService& prService)
        : repositoryService(repoService), workspaceService(workService), commitService(comService),
          historyService(histService), branchService(brService), mergeService(mrgService),
          revertService(revService), remoteService(remService), pullRequestService(prService) {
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
