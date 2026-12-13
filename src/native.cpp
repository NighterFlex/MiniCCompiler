#include "native.h"
#include <windows.h>
#include <fstream>
#include <stdexcept>

using namespace std;

namespace {

runtime_error windowsError(const string& action, DWORD code) {
    return runtime_error(action + " (Windows error " + to_string(code) + ").");
}

// Make a fresh folder for each run so we never overwrite another program.
string makeOutputFolder() {
    const string root = "minic-build";
    if (!CreateDirectoryA(root.c_str(), nullptr)) {
        const DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS) {
            throw windowsError("Could not create " + root, error);
        }
    }

    const string prefix = root + "\\run-" + to_string(GetCurrentProcessId()) + "-";
    for (unsigned int number = 1; ; ++number) {
        const string folder = prefix + to_string(number);
        if (CreateDirectoryA(folder.c_str(), nullptr)) {
            return folder;
        }
        const DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS) {
            throw windowsError("Could not create " + folder, error);
        }
    }
}

// Start a process directly so a shell never reads the command.
// Both commands use only the fixed names and space-free paths we make here.
DWORD runProcess(string command, const string& name) {
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    PROCESS_INFORMATION process{};
    if (!CreateProcessA(nullptr, &command[0], nullptr, nullptr, TRUE, 0,
                        nullptr, nullptr, &startup, &process)) {
        throw windowsError("Could not start " + name, GetLastError());
    }
    CloseHandle(process.hThread);

    // Wait for the build or program to finish before returning its exit code.
    DWORD exitCode = 0;
    const bool finished = WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0 &&
                          GetExitCodeProcess(process.hProcess, &exitCode);
    const DWORD error = finished ? ERROR_SUCCESS : GetLastError();
    CloseHandle(process.hProcess);
    if (!finished) {
        throw windowsError("Could not get the result from " + name, error);
    }
    return exitCode;
}

}

NativeProgram buildNativeProgram(const string& source) {
    const string folder = makeOutputFolder();
    const NativeProgram program{folder + "\\program.cpp", folder + "\\program.exe"};

    // Close the file before asking g++ to read it.
    ofstream output(program.sourcePath, ios::binary);
    output << source;
    output.close();
    if (!output) {
        throw runtime_error("Could not write " + program.sourcePath + ".");
    }

    const string command = "g++.exe -std=c++14 -static-libgcc -static-libstdc++ " +
                           program.sourcePath + " -o " + program.executablePath;
    if (runProcess(command, "g++") != 0) {
        throw runtime_error("g++ could not build " + program.sourcePath + ".");
    }
    return program;
}

int runNativeProgram(const NativeProgram& program) {
    return runProcess(program.executablePath, program.executablePath) == 0 ? 0 : 1;
}
