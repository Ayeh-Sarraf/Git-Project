#include <iostream>
#include <string>
#include <filesystem>
#include "core/Repository.h"
#include "storage/RepositoryStorage.h"
#include "storage/WorkspaceStorage.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"
#include "service/CommitService.h"
#include "service/HistoryService.h"
#include "service/BranchService.h"
#include "service/MergeService.h"
#include "service/RevertService.h"
#include "view/ConsoleView.h"
#include "exceptions/VcsException.h"
#include "tests/DevTests.h"

using namespace std;
using namespace core;
using namespace storage;
using namespace service;
using namespace view;
using namespace exceptions;

int main(int argc, char* argv[]) {
    string root = ".";

    if (argc > 1) {
        root = argv[1];
    }

    if (root == "--test") {
        runDevTests();
        return 0;
    }

    if (!filesystem::is_directory(root)) {
        cout << "Error: folder not found: " << root << endl;
        return 1;
    }

    try {
        Repository repository;
        RepositoryStorage repositoryStorage(root);
        WorkspaceStorage workspaceStorage(root);

        if (repositoryStorage.isInitialized()) {
            repositoryStorage.loadRepository(repository);
        }

        RepositoryService repositoryService(repositoryStorage, repository);
        WorkspaceService workspaceService(repository, workspaceStorage, repositoryStorage);
        CommitService commitService(repository, repositoryStorage);
        HistoryService historyService(repository);
        BranchService branchService(repository, workspaceStorage, repositoryStorage, workspaceService);
        MergeService mergeService(repository, workspaceStorage, repositoryStorage, workspaceService, commitService);
        RevertService revertService(repository, workspaceStorage, repositoryStorage, workspaceService, commitService);
        ConsoleView consoleView(repositoryService, workspaceService, commitService, historyService,
                                branchService, mergeService, revertService);

        consoleView.run();
    } catch (VcsException& e) {
        cout << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
