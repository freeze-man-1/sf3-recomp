// sf3 - the recompiled code's headers for the build being compiled: generated/default (devkit
// default.xex) or, with SF3_RETAIL, generated/retail (retail default.xex). Both define the same
// symbols, so host code includes this instead of a generated path.
#pragma once

#ifdef SF3_RETAIL
#include "generated/retail/sf3_retail_init.h"
#else
#include "generated/default/sf3_init.h"
#endif
