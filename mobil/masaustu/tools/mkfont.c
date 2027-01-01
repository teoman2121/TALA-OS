/* Mac'te calisir: sistem fontundan yumusatilmis (alpha) bitmap font uretir -> font.h */
#include <CoreText/CoreText.h>
#include <stdio.h>
#include <stdlib.h>

static void emit(const char *id, const char *face, double size, const char *chars) {
    CFStringRef name = CFStringCreateWithCString(0, face, kCFStringEncodingUTF8);
    CTFontRef f = CTFontCreateWithName(name, size, 0);
    CFStringRef s = CFStringCreateWithCString(0, chars, kCFStringEncodingUTF8);
    long n = CFStringGetLength(s);
    int pad = (int)(size / 8) + 1;
    int h = (int)(CTFontGetAscent(f) + CTFontGetDescent(f)) + pad + 2;
    static struct { int cp, adv, w, off; } g[256];
    unsigned off = 0;
    printf("static const u8 %s_a[] = {", id);
    for (long i = 0; i < n; i++) {
        UniChar c = CFStringGetCharacterAtIndex(s, i);
        CGGlyph gl = 0;
        CTFontGetGlyphsForCharacters(f, &c, &gl, 1);
        CGSize adv;
        CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &gl, &adv, 1);
        int a = (int)(adv.width + 0.5), w = a + 4;
        unsigned char *buf = calloc((size_t)w * h, 1);
        CGContextRef cx = CGBitmapContextCreate(buf, w, h, 8, w, 0, (CGBitmapInfo)kCGImageAlphaOnly);
        CGPoint p = CGPointMake(2, CTFontGetDescent(f) + 1);
        CTFontDrawGlyphs(f, &gl, &p, 1, cx);
        g[i].cp = c; g[i].adv = a; g[i].w = w; g[i].off = off;
        for (int k = 0; k < w * h; k++) printf("%d,", buf[k]);
        off += w * h;
        CGContextRelease(cx);
        free(buf);
    }
    printf("};\nstatic const Glyph %s_g[] = {", id);
    for (long i = 0; i < n; i++) printf("{%d,%d,%d,%d},", g[i].cp, g[i].adv, g[i].w, g[i].off);
    printf("};\nstatic const Font %s = {%d, %ld, %s_g, %s_a};\n", id, h, n, id, id);
}

int main(void) {
    static char all[1024];
    int k = 0;
    for (int c = 32; c < 127; c++) all[k++] = (char)c;
    strcpy(all + k, "ÇĞİÖŞÜçğıöşüéâîûÂÎÛ•·…×÷−←→↑↓°±");
    puts("typedef struct { u16 cp; u16 adv; u16 w; u32 off; } Glyph;");
    puts("typedef struct { int h, n; const Glyph *g; const u8 *a; } Font;");
    emit("F18", "ArialMT", 18, all);
    emit("F24", "ArialMT", 24, all);
    emit("F32", "Arial-BoldMT", 32, all);
    emit("F52", "Arial-BoldMT", 52, all);
    emit("F150", "ArialMT", 150, "0123456789: ");
    return 0;
}
