#ifndef MINIC_TARGET_H
#define MINIC_TARGET_H

#include "ir.h"

// Turn the optimized instructions into a complete C++ program.
std::string generateTargetCode(const std::vector<Quadruple>& code);

#endif
