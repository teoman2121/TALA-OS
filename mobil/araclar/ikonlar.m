// Masaustunun vektor cizimlerinden (masaustu/tools/openart.h) telefon icin keskin PNG'ler uretir.
// Kullanim: ikonlar <android klasoru>
#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
enum { T_IMAGE = 1, T_MASK = 2, T_FONT = 3, T_CURSOR = 4, T_TEXT = 5 };
static NSString *hedef;
static CGContextRef bgra_context(void *buf, int w, int h) {
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef cx = CGBitmapContextCreate(buf, w, h, 8, w * 4, cs, (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(cs);
    return cx;
}
static void png(NSString *yol, int w, int h, void (^ciz)(CGContextRef)) {
    CGContextRef cx = bgra_context(NULL, w, h);
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cx flipped:NO]];
    ciz(cx);
    [NSGraphicsContext restoreGraphicsState];
    CGImageRef im = CGBitmapContextCreateImage(cx);
    NSURL *u = [NSURL fileURLWithPath:[hedef stringByAppendingPathComponent:yol]];
    CGImageDestinationRef d = CGImageDestinationCreateWithURL((__bridge CFURLRef)u, (__bridge CFStringRef)UTTypePNG.identifier, 1, NULL);
    CGImageDestinationAddImage(d, im, NULL);
    if (!CGImageDestinationFinalize(d)) { fprintf(stderr, "yazilamadi: %s\n", yol.UTF8String); exit(1); }
    CFRelease(d); CGImageRelease(im); CGContextRelease(cx);
}
#define BOY 192
static NSMutableString *renkler;
static int karosuz; static uint32_t karo_ust, karo_alt;
// karolu ikon: <ad>.png tam kare, <ad>-g.png yalnizca cizim; karosuzlar (klasor, belge ...) oldugu gibi
static void add_icon(NSString *ad, NSImage *img) {
    for (int k = 0; k < 2; k++) {
        karosuz = k; karo_ust = karo_alt = 0;
        __block uint32_t u = 0, a = 0;
        png([NSString stringWithFormat:@"assets/ikon/%@%s.png", ad, k ? "-g" : ""], BOY, BOY, ^(CGContextRef cx) {
            (void)cx;
            NSImage *t = img.copy;
            t.cacheMode = NSImageCacheNever;
            [t drawInRect:NSMakeRect(0, 0, BOY, BOY) fromRect:NSMakeRect(12, 12, 104, 104) operation:NSCompositingOperationSourceOver fraction:1];
            u = karo_ust; a = karo_alt;
        });
        if (k) { if (u) [renkler appendFormat:@"%@\t%06X\t%06X\n", ad, u, a]; else [NSFileManager.defaultManager removeItemAtPath:[hedef stringByAppendingFormat:@"/assets/ikon/%@-g.png", ad] error:NULL]; }
        else if (!u) png([NSString stringWithFormat:@"assets/ikon/%@.png", ad], BOY, BOY, ^(CGContextRef cx) { (void)cx; [img drawInRect:NSMakeRect(0, 0, BOY, BOY) fromRect:NSMakeRect(2, 2, 124, 124) operation:NSCompositingOperationSourceOver fraction:1]; });
    }
    karosuz = 0;
}
static uint32_t *render_image(NSImage *img, int w, int h) { (void)img; return calloc((size_t)w * h, 4); }
static void add(NSString *n, int t, int w, int h, uint32_t e, const void *d, size_t s) { (void)n; (void)t; (void)w; (void)h; (void)e; (void)d; (void)s; }
static void font(NSString *a, NSFont *f, NSString *c) { (void)a; (void)f; (void)c; }
#pragma clang diagnostic ignored "-Wunused-function"
#include "openart-mobil.h"
#include "disk.h"

static void ahize_(double olcek, uint32_t c) { // telefon ahizesi
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *t = [NSAffineTransform transform];
    [t translateXBy:64 yBy:64]; [t rotateByDegrees:135]; [t scaleBy:olcek]; [t translateXBy:0 yBy:-8]; [t concat];
    NSBezierPath *b = [NSBezierPath bezierPath];
    [b moveToPoint:NSMakePoint(-32, 12)];
    [b curveToPoint:NSMakePoint(32, 12) controlPoint1:NSMakePoint(-22, 30) controlPoint2:NSMakePoint(22, 30)];
    S_(b, c, 15);
    F_(rr_(-43, -9, 23, 26, 7), c);
    F_(rr_(20, -9, 23, 26, 7), c);
    [NSGraphicsContext restoreGraphicsState];
}
static void logo_(CGContextRef cx, double x, double y, double s, CGColorRef c) {
    CGContextSaveGState(cx);
    CGContextTranslateCTM(cx, x - s / 2, y - s / 2);
    CGContextScaleCTM(cx, s / 100, s / 100);
    CGContextSetLineCap(cx, kCGLineCapRound);
    CGContextSetLineWidth(cx, 15);
    CGContextSetStrokeColorWithColor(cx, c);
    CGContextMoveToPoint(cx, 13, 60);
    CGContextAddCurveToPoint(cx, 28, 94, 72, 94, 87, 60);
    CGContextMoveToPoint(cx, 50, 58);
    CGContextAddLineToPoint(cx, 50, 13);
    CGContextStrokePath(cx);
    CGContextRestoreGState(cx);
}
static void mobil(void) {
    add_icon(@"telefon", canvas_(^{ tile_(0x5FE07C, 0x12A150); ahize_(0.98, 0xFFFFFF); }));
    add_icon(@"mesajlar", canvas_(^{
        tile_(0x63D2FF, 0x1F78E6);
        double p[] = {44, 50, 36, 28, 64, 42};
        shadow_(rr_(28, 42, 72, 52, 24), 0xFFFFFF);
        F_(poly_(p, 3), 0xFFFFFF); F_(rr_(28, 42, 72, 52, 24), 0xFFFFFF);
        for (int i = 0; i < 3; i++) F_(dot_(47 + i * 17, 68, 5), 0x3A8FEA);
    }));
    add_icon(@"kamera", canvas_(^{
        tile_(0xE3E6EB, 0xA3A9B4);
        F_(rr_(48, 84, 32, 14, 6), 0x2C2E35); shadow_(rr_(26, 36, 76, 54, 12), 0x2C2E35);
        F_(dot_(64, 62, 20), 0xF4F5F7); G_(dot_(64, 62, 16), 0x5E7BFF, 0x1B2146); F_(dot_(58, 68, 4.5), 0xCBD5FF); F_(dot_(91, 80, 3.5), 0xFFC53D);
    }));
    add_icon(@"masaustu", canvas_(^{
        tile_(0x3A2E7A, 0x120C2E);
        shadow_(rr_(26, 46, 76, 50, 7), 0xE8EAF0);
        G_(rr_(30, 50, 68, 42, 4), 0x6FB9FF, 0x6A4BD6);
        F_(rr_(42, 53, 44, 7, 3.5), 0xFFFFFF); F_(rr_(56, 36, 16, 12, 1), 0xB9BEC9); F_(rr_(46, 32, 36, 6, 3), 0xE8EAF0);
    }));
    add_icon(@"takvim", canvas_(^{ tile_(0xFFFFFF, 0xEDEEF2); })); // gun ve ay uygulama icinde yazilir
    add_icon(@"cop", canvas_(^{ bin_(0); }));
    for (int i = 0; i < 12; i++)
        png([NSString stringWithFormat:@"assets/tas/%d.png", i], 144, 144, ^(CGContextRef cx) {
            CGContextScaleCTM(cx, 2, 2);
            CGContextSetShadowWithColor(cx, CGSizeMake(0, -3), 5, [NSColor colorWithWhite:0 alpha:0.45].CGColor);
            CGContextBeginTransparencyLayer(cx, NULL);
            if (i < 6) piece_(i, 0xF7F4EE, 0x2B2B30, 0x2B2B30); else piece_(i - 6, 0x3B3C43, 0x121215, 0xE9E9EE);
            CGContextEndTransparencyLayer(cx);
        });
    // uygulama simgesi: katmanli (arka 432, on 432, tek renk)
    png(@"res/mipmap-xxxhdpi/ic_on.png", 432, 432, ^(CGContextRef cx) { logo_(cx, 216, 212, 168, NSColor.whiteColor.CGColor); });
    png(@"res/mipmap-xxxhdpi/ic_arka.png", 432, 432, ^(CGContextRef cx) {
        (void)cx;
        G_([NSBezierPath bezierPathWithRect:NSMakeRect(0, 0, 432, 432)], 0x4B4FD0, 0x140B33);
        uint32_t r[] = {0x2F3E94, 0x332A7C, 0x1F1550};
        for (int k = 0; k < 3; k++) {
            NSBezierPath *b = [NSBezierPath bezierPath];
            [b moveToPoint:NSMakePoint(0, 0)];
            for (int x = 0; x <= 432; x += 4) [b lineToPoint:NSMakePoint(x, 190 - k * 58 + 22 * sin(x / 70.0 + k * 2.1) + 10 * sin(x / 31.0 + k))];
            [b lineToPoint:NSMakePoint(432, 0)]; [b closePath];
            F_(b, r[k]);
        }
    });
}
int main(int n, char **a) { @autoreleasepool {
    if (n < 2) return 2;
    hedef = @(a[1]);
    renkler = [NSMutableString string];
    open_icons();
    add_icon(@"disk", disk_icon());
    mobil();
    [renkler writeToFile:[hedef stringByAppendingPathComponent:@"assets/ikon/renk.txt"] atomically:YES encoding:NSUTF8StringEncoding error:NULL];
    NSMutableString *s = [NSMutableString string];
    for (unsigned i = 0; i < sizeof SYMS / sizeof SYMS[0]; i++) [s appendFormat:@"%s\t%s\n", SYMS[i][0], SYMS[i][1]];
    [s writeToFile:[hedef stringByAppendingPathComponent:@"assets/simgeler.txt"] atomically:YES encoding:NSUTF8StringEncoding error:NULL];
    for (NSString *y in @[@"/System/Library/Fonts/MuktaMahee.ttc", @"/System/Library/Fonts/Supplemental/PTMono.ttc"]) {
        NSArray *d = CFBridgingRelease(CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)[NSURL fileURLWithPath:y]));
        for (NSUInteger i = 0; i < d.count; i++) printf("%s %lu %s\n", y.lastPathComponent.UTF8String, i, [CFBridgingRelease(CTFontDescriptorCopyAttribute((__bridge CTFontDescriptorRef)d[i], kCTFontNameAttribute)) UTF8String]);
    }
} return 0; }
