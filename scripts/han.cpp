// Optional offline regeneration tool. Input is LVGL v9.3.0 SourceHanSansSC-Normal.otf.
#include <ft2build.h>
#include FT_FREETYPE_H
#include <cstdio>
int main(int argc, char **argv) {
    FT_Library lib;
    FT_Face face;
    if (argc != 2 || FT_Init_FreeType(&lib) || FT_New_Face(lib, argv[1], 0, &face) ||
        FT_Set_Pixel_Sizes(face, 0, 16))
        return 1;
    puts("// Pocket Han 16, derived from Adobe Source Han Sans SC. SIL OFL 1.1. See "
         "licenses/SourceHanSansSC.");
    puts("static const unsigned short han[][16]={");
    for (int i = 0x4e00; i <= 0x9fff; i++) {
        unsigned short rows[16] = {};
        if (FT_Get_Char_Index(face, i) && !FT_Load_Char(face, i, FT_LOAD_RENDER)) {
            auto g = face->glyph;
            for (unsigned y = 0; y < g->bitmap.rows; y++)
                for (unsigned x = 0; x < g->bitmap.width; x++) {
                    int u = x + g->bitmap_left, v = y + 14 - g->bitmap_top;
                    if (u >= 0 && u < 16 && v >= 0 && v < 16 &&
                        g->bitmap.buffer[y * g->bitmap.pitch + x] >= 88)
                        rows[v] |= 1 << u;
                }
        }
        printf("{");
        for (auto row : rows)
            printf("%u,", row);
        puts("},");
    }
    puts("};");
    FT_Done_Face(face);
    FT_Done_FreeType(lib);
}
