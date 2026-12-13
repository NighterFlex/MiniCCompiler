#ifndef MINIC_NATIVE_H
#define MINIC_NATIVE_H

#include <string>

struct NativeProgram {
    std::string sourcePath;
    std::string executablePath;
};

NativeProgram buildNativeProgram(const std::string& source);
int runNativeProgram(const NativeProgram& program);

#endif
