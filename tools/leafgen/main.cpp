// sf3_leafgen: the build machine's copy of the translator (CMakeLists.txt runs it after the code
// generator). A release runs the same code as spectralforce3 --leafgen.
#include "leafgen.h"

int main(int argc, char** argv) { return sf3::leafgen::Main(argc, argv); }
