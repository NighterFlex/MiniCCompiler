#ifndef MINIC_OPTIMIZER_H
#define MINIC_OPTIMIZER_H

#include "ir.h"

// Simplify a copy so the compiler can still show the original instructions.
std::vector<Quadruple> optimizeIntermediateCode(const std::vector<Quadruple>& code);

#endif
