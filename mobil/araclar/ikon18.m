// iOS 18'in renk ve simge dilinde ozgun ikonlar (hazir gorsel okunmaz). Her ikonun acik ve koyu (-k) surumu, koseleri kesilmemis 256 piksel PNG.
// Derleme ve calistirma: araclar/ikon18.sh
#import <AppKit/AppKit.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#define BOY 256
static NSString *hedef;
static int K; // 1: koyu surum
typedef uint32_t u32;
static NSColor *C(u32 c) { return [NSColor colorWithSRGBRed:((c >> 16) & 255) / 255.0 green:((c >> 8) & 255) / 255.0 blue:(c & 255) / 255.0 alpha:1]; }
static NSBezierPath *rr(double x, double y, double w, double h, double r) { return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:r yRadius:r]; }
static NSBezierPath *dai(double x, double y, double r) { return [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - r, y - r, 2 * r, 2 * r)]; }
static NSBezierPath *cok(const double *p, int n, double yuv) { // koseleri yuvarlanmis cokgen
    CGMutablePathRef q = CGPathCreateMutable();
    CGPathMoveToPoint(q, NULL, (p[0] + p[2 * n - 2]) / 2, (p[1] + p[2 * n - 1]) / 2);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; CGPathAddArcToPoint(q, NULL, p[2 * i], p[2 * i + 1], (p[2 * i] + p[2 * j]) / 2, (p[2 * i + 1] + p[2 * j + 1]) / 2, yuv); }
    CGPathCloseSubpath(q);
    NSBezierPath *b = [NSBezierPath bezierPathWithCGPath:q];
    CGPathRelease(q);
    return b;
}
static void F(NSBezierPath *b, u32 c) { [C(c) setFill]; [b fill]; }
static void G(NSBezierPath *b, u32 u, u32 a) { [[[NSGradient alloc] initWithStartingColor:C(u) endingColor:C(a)] drawInBezierPath:b angle:-90]; }
static void Ci(NSBezierPath *b, u32 c, double w) { [C(c) setStroke]; b.lineWidth = w; b.lineCapStyle = NSLineCapStyleRound; b.lineJoinStyle = NSLineJoinStyleRound; [b stroke]; }
static void L(double x0, double y0, double x1, double y1, u32 c, double w) { NSBezierPath *b = [NSBezierPath bezierPath]; [b moveToPoint:NSMakePoint(x0, y0)]; [b lineToPoint:NSMakePoint(x1, y1)]; Ci(b, c, w); }
static void zem(u32 u, u32 a) { G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x313133 : u, K ? 0x141415 : a); }
// beyaz cizim; koyu surumde uygulamanin renginde gecisle boyanir
static void boya(u32 u, u32 a, void (^ciz)(void)) {
    CGContextRef c = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextBeginTransparencyLayer(c, NULL);
    ciz();
    if (K) { NSGraphicsContext.currentContext.compositingOperation = NSCompositingOperationSourceAtop; G([NSBezierPath bezierPathWithRect:NSMakeRect(0, 0, 100, 100)], u, a); }
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
}
static void dondur(double x, double y, double aci, double s, void (^ciz)(void)) {
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *t = [NSAffineTransform transform];
    [t translateXBy:x yBy:y]; [t rotateByDegrees:aci]; [t scaleBy:s]; [t concat];
    ciz();
    [NSGraphicsContext restoreGraphicsState];
}
static void ikon(NSString *ad, void (^ciz)(void)) {
    for (K = 0; K < 2; K++) {
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef cx = CGBitmapContextCreate(NULL, BOY, BOY, 8, BOY * 4, cs, (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
        CGColorSpaceRelease(cs);
        CGContextScaleCTM(cx, BOY / 100.0, BOY / 100.0);
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cx flipped:NO]];
        ciz();
        [NSGraphicsContext restoreGraphicsState];
        CGImageRef im = CGBitmapContextCreateImage(cx);
        CGImageDestinationRef d = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:[hedef stringByAppendingFormat:@"/%@%s.png", ad, K ? "-k" : ""]], (__bridge CFStringRef)UTTypePNG.identifier, 1, NULL);
        CGImageDestinationAddImage(d, im, NULL);
        if (!CGImageDestinationFinalize(d)) exit(1);
        CFRelease(d); CGImageRelease(im); CGContextRelease(cx);
    }
}
static NSBezierPath *disli(double x, double y, double r1, double r0, int n) {
    NSBezierPath *b = [NSBezierPath bezierPath];
    for (int i = 0; i < n * 4; i++) { double a = 2 * M_PI * (i + 0.5) / (n * 4), r = (i % 4 == 1 || i % 4 == 2) ? r1 : r0; NSPoint p = NSMakePoint(x + r * cos(a), y + r * sin(a)); if (i) [b lineToPoint:p]; else [b moveToPoint:p]; }
    [b closePath];
    return b;
}
static void klasor(double x, double y, double s) { // dosya uygulamalarinin mavi klasoru
    dondur(x, y, 0, s, ^{
        G(rr(-34, 2, 34, 24, 6), 0x7CC8FF, 0x4FA9F7);
        G(rr(-34, -25, 68, 44, 7), 0x6CC3FF, 0x0F87F5);
        F(rr(-34, 12, 68, 1.2, 0.6), 0x9AD7FF);
    });
}
int main(int n, char **a) { @autoreleasepool {
    if (n < 2) return 2;
    hedef = @(a[1]);
    ikon(@"telefon", ^{ zem(0x6BE675, 0x21C13F); boya(0x6BE675, 0x21C13F, ^{ dondur(50, 50, 135, 0.92, ^{
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(-27, 3)]; [b curveToPoint:NSMakePoint(27, 3) controlPoint1:NSMakePoint(-17, 20) controlPoint2:NSMakePoint(17, 20)];
        Ci(b, 0xFFFFFF, 12.5);
        F(rr(-37, -15, 19.5, 23, 6.5), 0xFFFFFF); F(rr(17.5, -15, 19.5, 23, 6.5), 0xFFFFFF);
    }); }); });
    ikon(@"mesajlar", ^{ zem(0x6BE675, 0x21C13F); boya(0x6BE675, 0x21C13F, ^{
        F([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(18, 27, 64, 53)], 0xFFFFFF);
        NSBezierPath *k = [NSBezierPath bezierPath];
        [k moveToPoint:NSMakePoint(27, 41)]; [k curveToPoint:NSMakePoint(21, 21) controlPoint1:NSMakePoint(30, 33) controlPoint2:NSMakePoint(26, 25)];
        [k curveToPoint:NSMakePoint(45, 30) controlPoint1:NSMakePoint(30, 20) controlPoint2:NSMakePoint(39, 24)]; [k closePath];
        F(k, 0xFFFFFF);
    }); });
    ikon(@"tarayici", ^{ zem(0xFFFFFF, 0xECEFF4);
        G(dai(50, 50, 35), 0x2DB4FF, 0x0B62EA);
        u32 b = K ? 0x1F2024 : 0xFFFFFF;
        [NSGraphicsContext saveGraphicsState]; [dai(50, 50, 35) addClip];
        Ci([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(34.5, 15, 31, 70)], b, 3.2);
        L(50, 12, 50, 88, b, 3.2); L(12, 50, 88, 50, b, 3.2);
        Ci([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(4, 64, 92, 60)], b, 3.2); Ci([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(4, -24, 92, 60)], b, 3.2);
        [NSGraphicsContext restoreGraphicsState];
    });
    ikon(@"muzik", ^{ zem(0xFF6A82, 0xF7203A); boya(0xFF6A82, 0xF7203A, ^{
        double k[] = {39, 76, 75, 84, 75, 69, 39, 61};
        F(cok(k, 4, 2.5), 0xFFFFFF);
        L(41.5, 70, 41.5, 31, 0xFFFFFF, 5.4); L(72.4, 76, 72.4, 39, 0xFFFFFF, 5.4);
        dondur(33.5, 29.5, 18, 1, ^{ F([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(-11.5, -8.6, 23, 17.2)], 0xFFFFFF); });
        dondur(64.4, 37.5, 18, 1, ^{ F([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(-11.5, -8.6, 23, 17.2)], 0xFFFFFF); });
    }); });
    ikon(@"kamera", ^{ zem(0xE9E9EE, 0xC6C6CD);
        u32 g = K ? 0xE6E6EA : 0x1D1D1F, z = K ? 0x242426 : 0xDADADF;
        double t[] = {38, 79, 62, 79, 68, 66, 32, 66};
        F(cok(t, 4, 4), g); F(rr(14, 24, 72, 48, 11), g);
        F(dai(50, 47, 18), z); F(dai(50, 47, 14), g); F(dai(50, 47, 9.5), K ? 0x3A3A3E : 0x3E3E43); F(dai(76, 62, 3), 0xFFC53D);
    });
    ikon(@"fotograflar", ^{ zem(0xFFFFFF, 0xF4F5F8);
        [NSGraphicsContext saveGraphicsState]; [rr(15, 17, 70, 66, 15) addClip];
        G(rr(15, 17, 70, 66, 0), 0x74D3FF, 0xCDEFFF);
        G(dai(66, 65, 9.5), 0xFFE066, 0xFFB302);
        double p[] = {-6, 12, 34, 62, 72, 12}, q[] = {38, 10, 69, 49, 104, 10};
        G(cok(p, 3, 5), 0xFF7BA5, 0xB452E8); G(cok(q, 3, 5), 0x54E0A6, 0x0FA57C);
        [NSGraphicsContext restoreGraphicsState];
    });
    ikon(@"notlar", ^{ zem(0xFFFFFF, 0xFAFAFA);
        G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, 71, 102, 30)], 0xFFE04D, 0xFFC400);
        F([NSBezierPath bezierPathWithRect:NSMakeRect(-1, 70, 102, 1.2)], K ? 0x1A1A1B : 0xE3B000);
        for (int i = 0; i < 3; i++) F(rr(15, 53 - i * 17, i == 2 ? 44 : 70, 4.6, 2.3), K ? 0x6A6A70 : 0xC8C8CD);
    });
    ikon(@"animsatici", ^{ zem(0xFFFFFF, 0xFAFAFC);
        u32 r[] = {0x1C8CFF, 0xFF453A, 0xFF9F0A};
        for (int i = 0; i < 3; i++) { double y = 75 - i * 25; Ci(dai(21, y, 7.2), r[i], 2.2); F(dai(21, y, 4.3), r[i]); F(rr(37, y - 1.6, 50, 3.2, 1.6), K ? 0x6A6A70 : 0xC8C8CD); }
    });
    ikon(@"hesap", ^{ K = K; G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x313133 : 0x2F2F31, K ? 0x141415 : 0x0B0B0C);
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) F(dai(18.8 + x * 20.8, 81.2 - y * 20.8, 8.6), x == 3 ? 0xFF9F0A : y == 0 ? 0xB0B0B5 : 0x5E5E63);
    });
    ikon(@"ayarlar", ^{ zem(0xE8E8ED, 0xB4B4BB);
        u32 u = K ? 0xC9C9CF : 0x6E6E75, a = K ? 0x8D8D94 : 0x3C3C41, z = K ? 0x232325 : 0xD0D0D6;
        G(disli(50, 50, 38.5, 33.5, 24), u, a); F(dai(50, 50, 27.5), z);
        G(dai(50, 50, 24.5), u, a); F(dai(50, 50, 18.5), z);
        for (int i = 0; i < 3; i++) { double w = M_PI / 2 + i * 2 * M_PI / 3; L(50, 50, 50 + 25 * cos(w), 50 + 25 * sin(w), i ? a : u, 6); }
        F(dai(50, 50, 7.5), u); F(dai(50, 50, 3.4), z);
    });
    ikon(@"dosyalar", ^{ zem(0xFFFFFF, 0xF3F5F8); klasor(50, 50, 1); });
    ikon(@"magaza", ^{ zem(0x29C4FF, 0x1264F2); boya(0x29C4FF, 0x1264F2, ^{
        NSBezierPath *k = [NSBezierPath bezierPath];
        [k appendBezierPathWithArcWithCenter:NSMakePoint(50, 66) radius:13.5 startAngle:0 endAngle:180];
        Ci(k, 0xFFFFFF, 5.2); double t[] = {20, 67, 80, 67, 84, 18, 16, 18}; F(cok(t, 4, 9), 0xFFFFFF);
      }); u32 o = K ? 0x1E1E20 : 0x1C7BF6; L(50, 56, 50, 32, o, 6); L(39, 42, 50, 31, o, 6); L(61, 42, 50, 31, o, 6); });
    ikon(@"posta", ^{ zem(0x2FC0FF, 0x1168F5); boya(0x2FC0FF, 0x1168F5, ^{ F(rr(15, 27, 70, 47, 8), 0xFFFFFF); });
        u32 o = K ? 0x1E1E20 : 0x2A92FB; NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(18, 69)]; [b curveToPoint:NSMakePoint(82, 69) controlPoint1:NSMakePoint(50, 37) controlPoint2:NSMakePoint(50, 37)]; Ci(b, o, 3); L(18, 31, 39, 50, o, 3); L(82, 31, 61, 50, o, 3); });
    ikon(@"haritalar", ^{ F([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x2A2C2F : 0xF1EFE7);
        double s[] = {58, 101, 101, 101, 101, 52, 78, 60}, y[] = {-1, -1, 46, -1, 40, 30, -1, 44}; F(cok(s, 4, 3), K ? 0x1F4E78 : 0x8CCBF7); F(cok(y, 4, 3), K ? 0x28503A : 0xA9DDA0);
        for (int k = 0; k < 2; k++) { u32 c = k ? (K ? 0x5A5D63 : 0xFFFFFF) : (K ? 0x1C1D20 : 0xD9D5C9); double w = k ? 7 : 9.5; L(-4, 62, 104, 34, c, w); L(30, -4, 52, 104, c, w); }
        L(-4, 88, 104, 78, K ? 0x8A6A1E : 0xFFD25E, 6);
        F(dai(52, 47, 21), 0xFFFFFF); G(dai(52, 47, 17), 0x45A8FF, 0x0A6CF5); double o[] = {52, 58, 60, 38, 52, 42.5, 44, 38}; F(cok(o, 4, 1.2), 0xFFFFFF);
    });
    ikon(@"hava", ^{ zem(0x1E74E8, 0x74C8FB); G(dai(64, 62, 17), 0xFFE766, 0xFFBE0B);
        boya(0xFFFFFF, 0xC9D6E6, ^{ F(rr(15, 26, 64, 25, 12.5), 0xFFFFFF); F(dai(40, 47, 17), 0xFFFFFF); F(dai(59, 42, 12.5), 0xFFFFFF); }); });
    ikon(@"kisiler", ^{ zem(0xDCDCE1, 0xB2B2B9); u32 r[] = {0xFF9F0A, 0x30D158, 0x0A84FF};
        for (int i = 0; i < 3; i++) F(rr(76, 62 - i * 20, 12, 15, 4), r[i]);
        F(rr(16, 15, 64, 70, 11), K ? 0x48484C : 0xFFFFFF); u32 k = K ? 0xB9B9C0 : 0x8E8E95; F(dai(48, 58, 11.5), k);
        [NSGraphicsContext saveGraphicsState]; [rr(16, 15, 64, 70, 11) addClip]; F([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(26, 2, 44, 39)], k); [NSGraphicsContext restoreGraphicsState]; });
    ikon(@"pusula", ^{ G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x313133 : 0x1B1B1D, K ? 0x141415 : 0x050506);
        for (int i = 0; i < 48; i++) { double w = i * M_PI / 24; int b = i % 12 == 0; L(50 + (b ? 27 : 31) * sin(w), 50 + (b ? 27 : 31) * cos(w), 50 + 37 * sin(w), 50 + 37 * cos(w), b ? 0xFFFFFF : 0x8E8E93, b ? 3 : 1.4); }
        double o[] = {50, 73, 59, 50, 41, 50}, q[] = {50, 27, 59, 50, 41, 50}; F(cok(o, 3, 1), 0xFF453A); F(cok(q, 3, 1), 0xF2F2F7); F(dai(50, 50, 4), 0x1B1B1D); });
    ikon(@"cizim", ^{ zem(0xFFFFFF, 0xF4F5F8); NSBezierPath *b = [NSBezierPath bezierPath]; [b moveToPoint:NSMakePoint(16, 30)];
        [b curveToPoint:NSMakePoint(50, 52) controlPoint1:NSMakePoint(24, 92) controlPoint2:NSMakePoint(42, 88)]; [b curveToPoint:NSMakePoint(84, 70) controlPoint1:NSMakePoint(58, 14) controlPoint2:NSMakePoint(76, 14)];
        boya(0x5AC8FA, 0x3478F6, ^{ Ci(b, 0x2F7BF6, 8.5); }); F(rr(64, 72, 15, 15, 4), 0xFFCC00); F(dai(24, 19, 7), 0xFF5A5F); });
    ikon(@"terminal", ^{ G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], 0x38383B, 0x121214); L(22, 66, 38, 52, 0x4BE07A, 6.5); L(38, 52, 22, 38, 0x4BE07A, 6.5); L(47, 37, 70, 37, 0xF2F2F7, 6.5); });
    ikon(@"gorev", ^{ G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], 0x38383B, 0x121214); NSBezierPath *b = [NSBezierPath bezierPath]; double p[] = {12, 48, 30, 48, 38, 74, 50, 22, 59, 58, 65, 48, 88, 48}; [b moveToPoint:NSMakePoint(p[0], p[1])]; for (int i = 1; i < 7; i++) [b lineToPoint:NSMakePoint(p[2 * i], p[2 * i + 1])]; Ci(b, 0x32D74B, 5.5); });
    ikon(@"masa", ^{ zem(0x6A6CF7, 0x3A2BB8); boya(0x9EA0FF, 0x6A6CF7, ^{ F(rr(15, 34, 70, 46, 7), 0xFFFFFF); F(rr(43, 23, 14, 14, 1), 0xFFFFFF); F(rr(32, 19, 36, 6, 3), 0xFFFFFF); }); G(rr(20, 39, 60, 36, 3.5), 0x67C4FF, 0x7A5CF0); });
    ikon(@"destek", ^{ zem(0xFFC24A, 0xFF8A00); boya(0xFFC24A, 0xFF8A00, ^{ F(dai(50, 50, 34), 0xFFFFFF); }); u32 o = K ? 0x1E1E20 : 0xFF9500;
        NSBezierPath *b = [NSBezierPath bezierPath]; [b moveToPoint:NSMakePoint(39, 58)]; [b curveToPoint:NSMakePoint(50, 43) controlPoint1:NSMakePoint(39, 78) controlPoint2:NSMakePoint(72, 72)]; Ci(b, o, 7); [b moveToPoint:NSMakePoint(39, 58)]; F(dai(50, 30.5, 4.4), o); });
    ikon(@"metin", ^{ zem(0xFFFFFF, 0xF1F2F5); for (int i = 0; i < 4; i++) F(rr(20, 74 - i * 14, i == 3 ? 28 : 58, 4.4, 2.2), K ? 0x6A6A70 : 0xC8C8CD); dondur(66, 36, 45, 1, ^{ G(rr(-5.5, -22, 11, 42, 3), 0xFFB340, 0xFF9500); double t[] = {-5.5, -22, 5.5, -22, 0, -32}; F(cok(t, 3, 0.8), 0x4A4A4E); F(rr(-5.5, 14, 11, 8, 3), 0xFF6B7A); }); });
    ikon(@"satranc", ^{ G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x313133 : 0xEBD5B0, K ? 0x141415 : 0xD9BC8C); for (int i = 0; i < 2; i++) F([NSBezierPath bezierPathWithRect:NSMakeRect(i ? 50 : -1, i ? -1 : 50, 51, 51)], K ? 0x3E352C : 0xA97B50);
        u32 c = K ? 0xF0E4D2 : 0x2B2320; double g[] = {33, 30, 67, 30, 60, 58, 40, 58}; F(rr(27, 20, 46, 11, 4), c); F(cok(g, 4, 3), c); F(rr(33, 55, 34, 7, 3), c); F(dai(50, 72, 12.5), c); });
    ikon(@"asistan", ^{ // gun batimi dalgalari: sesin dalgasi, TALA'nin kumullari
        G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x3A2A52 : 0xFFD9A0, K ? 0x141018 : 0xF08A5B);
        F(dai(66, 70, 11), K ? 0xF3A765 : 0xFFF6E4);
        u32 r[] = {K ? 0x94406A : 0xDD6A4D, K ? 0x6A3566 : 0x94406A, K ? 0x3F2858 : 0x4A2A63}; double t[] = {56, 40, 23}, g[] = {13, 11, 8};
        for (int i = 0; i < 3; i++) { NSBezierPath *b = [NSBezierPath bezierPath]; [b moveToPoint:NSMakePoint(-1, -1)];
            for (double x = -1; x <= 101; x += 1) [b lineToPoint:NSMakePoint(x, t[i] + g[i] * (0.65 * sin(x / (15.0 + 4 * i) + 2.2 * i + 0.4) + 0.35 * sin(x / (7.5 + i) - i)))];
            [b lineToPoint:NSMakePoint(101, -1)]; [b closePath]; F(b, r[i]); } });
    ikon(@"bul", ^{ // gun batiminda kumullarin ustunde bir konum ignesi
        G([NSBezierPath bezierPathWithRect:NSMakeRect(-1, -1, 102, 102)], K ? 0x22304A : 0x5FC3E4, K ? 0x10131C : 0x3A6FD8);
        u32 r[] = {K ? 0x2C4A73 : 0x8ED6F2, K ? 0x1F3556 : 0x5AA6EC}; double t[] = {34, 20}, g[] = {7, 6};
        for (int i = 0; i < 2; i++) { NSBezierPath *b = [NSBezierPath bezierPath]; [b moveToPoint:NSMakePoint(-1, -1)];
            for (double x = -1; x <= 101; x += 1) [b lineToPoint:NSMakePoint(x, t[i] + g[i] * sin(x / (17.0 + 5 * i) + 1.9 * i + 0.6))];
            [b lineToPoint:NSMakePoint(101, -1)]; [b closePath]; F(b, r[i]); }
        NSBezierPath *p = [NSBezierPath bezierPath]; [p moveToPoint:NSMakePoint(50, 22)];
        [p curveToPoint:NSMakePoint(26, 62) controlPoint1:NSMakePoint(40, 36) controlPoint2:NSMakePoint(26, 47)];
        [p curveToPoint:NSMakePoint(50, 86) controlPoint1:NSMakePoint(26, 75.3) controlPoint2:NSMakePoint(36.7, 86)];
        [p curveToPoint:NSMakePoint(74, 62) controlPoint1:NSMakePoint(63.3, 86) controlPoint2:NSMakePoint(74, 75.3)];
        [p curveToPoint:NSMakePoint(50, 22) controlPoint1:NSMakePoint(74, 47) controlPoint2:NSMakePoint(60, 36)]; [p closePath];
        G(p, 0xFFB45E, 0xE8573F); F(dai(50, 62, 9.5), 0xFFFFFF); });
    ikon(@"klasor", ^{ klasor(50, 50, 1.38); });
} return 0; }
