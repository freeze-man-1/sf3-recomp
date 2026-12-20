// Dumps the decrypted/decompressed PE image of an XEX2, plus sections and imports.
#include <image.h>
#include <xex.h>
#include <file.h>
#include <cstdio>
int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: xexdump in.xex out.pe\n"); return 1; }
    auto file = LoadFile(argv[1]);
    auto image = Xex2LoadImage(file.data(), file.size());
    if (!image.data) { fprintf(stderr, "load failed\n"); return 1; }
    FILE* f = fopen(argv[2], "wb"); fwrite(image.data.get(), 1, image.size, f); fclose(f);
    printf("base=%08zx size=%08x entry=%08zx\n", image.base, image.size, image.entry_point);
    for (auto& s : image.sections) printf("section %-8s %08zx %08x %s\n", s.name.c_str(), s.base, s.size, (s.flags & SectionFlags_Code) ? "code" : "");
    for (auto& sym : image.symbols) printf("import %08zx %s\n", sym.address, sym.name.c_str());
}
