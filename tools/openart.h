// Ozgun gorseller: ikonlar, simgeler, imlecler, satranc taslari ve acik lisansli yazi tipleri.
// mkassets.m -DTALA_OPEN ile derlenince kullanilir. Apple'a ait hicbir gorsel okunmaz;
// yerlesim ayni kalsin diye yalnizca sistem yazi tipinin olculeri (sayi olarak) alinir.
// Yazi tipleri: Mukta Mahee (SIL OFL 1.1) ve PT Mono (ParaType Free Font License), bkz. assets/FONTS.txt.

static int o_nominal = 13, o_mono, o_bold; // font() bunlarla calisir

// ---- cizim kisayollari (128x128 tuval, y yukari) ----
static NSColor *C_(uint32_t c) {
    return [NSColor colorWithSRGBRed:((c >> 16) & 255) / 255.0 green:((c >> 8) & 255) / 255.0 blue:(c & 255) / 255.0 alpha:1];
}
static NSBezierPath *rr_(double x, double y, double w, double h, double r) {
    return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:r yRadius:r];
}
static NSBezierPath *dot_(double x, double y, double r) {
    return [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - r, y - r, 2 * r, 2 * r)];
}
static NSBezierPath *poly_(const double *p, int n) {
    NSBezierPath *b = [NSBezierPath bezierPath];
    [b moveToPoint:NSMakePoint(p[0], p[1])];
    for (int i = 1; i < n; i++) [b lineToPoint:NSMakePoint(p[2 * i], p[2 * i + 1])];
    [b closePath];
    return b;
}
static void F_(NSBezierPath *b, uint32_t c) { [C_(c) setFill]; [b fill]; }
static void S_(NSBezierPath *b, uint32_t c, double w) {
    [C_(c) setStroke];
    b.lineWidth = w;
    b.lineCapStyle = NSLineCapStyleRound;
    b.lineJoinStyle = NSLineJoinStyleRound;
    [b stroke];
}
static void L_(double x0, double y0, double x1, double y1, uint32_t c, double w) {
    NSBezierPath *b = [NSBezierPath bezierPath];
    [b moveToPoint:NSMakePoint(x0, y0)];
    [b lineToPoint:NSMakePoint(x1, y1)];
    S_(b, c, w);
}
static void G_(NSBezierPath *b, uint32_t top, uint32_t bottom) {
    [[[NSGradient alloc] initWithStartingColor:C_(top) endingColor:C_(bottom)] drawInBezierPath:b angle:-90];
}
static void shadow_(NSBezierPath *b, uint32_t c) {
    CGContextRef cx = NSGraphicsContext.currentContext.CGContext;
    double k = fabs(CGContextGetCTM(cx).a);
    CGContextSaveGState(cx);
    CGContextSetShadowWithColor(cx, CGSizeMake(0, -2.5 * k), 5 * k, [NSColor colorWithWhite:0 alpha:0.32].CGColor);
    F_(b, c);
    CGContextRestoreGState(cx);
}
static NSBezierPath *tile_path(void) { return rr_(12, 12, 104, 104, 24); }
static void tile_(uint32_t top, uint32_t bottom) { shadow_(tile_path(), bottom); G_(tile_path(), top, bottom); }
static NSImage *canvas_(void (^draw)(void)) {
    return [NSImage imageWithSize:NSMakeSize(128, 128) flipped:NO drawingHandler:^BOOL(NSRect r) { draw(); return YES; }];
}
static void gear_(double x, double y, double r1, double r0, int teeth, uint32_t c) {
    NSBezierPath *b = [NSBezierPath bezierPath];
    for (int i = 0; i < teeth * 4; i++) {
        double a = 2 * M_PI * i / (teeth * 4), r = (i % 4 == 1 || i % 4 == 2) ? r1 : r0;
        NSPoint p = NSMakePoint(x + r * cos(a), y + r * sin(a));
        if (i) [b lineToPoint:p]; else [b moveToPoint:p];
    }
    [b closePath];
    F_(b, c);
}
static void mountains_(double x, double y, double w, double h, uint32_t far_, uint32_t near_) {
    double a[] = {x, y, x, y + h * .35, x + w * .3, y + h * .9, x + w * .5, y + h * .5, x + w * .68, y + h * .75, x + w, y + h * .3, x + w, y};
    double b[] = {x, y, x, y + h * .2, x + w * .22, y + h * .5, x + w * .45, y + h * .22, x + w * .8, y + h * .55, x + w, y + h * .15, x + w, y};
    F_(poly_(a, 7), far_);
    F_(poly_(b, 7), near_);
}
static void pencil_(double x0, double y0, double x1, double y1, double w) {
    double dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy), ux = dx / l, uy = dy / l, px = -uy * w / 2, py = ux * w / 2;
    double tip = w * 1.3;
    double body[] = {x0 + ux * tip + px, y0 + uy * tip + py, x1 - ux * w + px, y1 - uy * w + py,
                     x1 - ux * w - px, y1 - uy * w - py, x0 + ux * tip - px, y0 + uy * tip - py};
    double cone[] = {x0, y0, x0 + ux * tip + px, y0 + uy * tip + py, x0 + ux * tip - px, y0 + uy * tip - py};
    double lead[] = {x0, y0, x0 + ux * tip * .4 + px * .4, y0 + uy * tip * .4 + py * .4, x0 + ux * tip * .4 - px * .4, y0 + uy * tip * .4 - py * .4};
    double cap[] = {x1 - ux * w + px, y1 - uy * w + py, x1 + px, y1 + py, x1 - px, y1 - py, x1 - ux * w - px, y1 - uy * w - py};
    F_(poly_(body, 4), 0xF5B62E);
    F_(poly_(cone, 3), 0xF3D9B1);
    F_(poly_(lead, 3), 0x3A3A3E);
    F_(poly_(cap, 4), 0xE8657F);
}

// ---- satranc taslari (72x72, y yukari): 0 K, 1 Q, 2 R, 3 B, 4 N, 5 P ----
static void piece_(int k, uint32_t fill, uint32_t ink, uint32_t eye) {
    double lw = 2.2;
#define PART(path) do { NSBezierPath *q_ = (path); F_(q_, fill); S_(q_, ink, lw); } while (0)
#define POLY(...) ({ double v_[] = {__VA_ARGS__}; poly_(v_, (int)(sizeof v_ / sizeof v_[0] / 2)); })
    if (k == 5) {
        PART(POLY(26, 17, 46, 17, 40, 38, 32, 38));
        PART(rr_(26, 37, 20, 5, 2.5));
        PART(dot_(36, 49, 9.5));
    } else if (k == 2) {
        PART(POLY(24, 17, 48, 17, 45, 44, 27, 44));
        PART(POLY(20, 44, 52, 44, 52, 60, 45.5, 60, 45.5, 54, 39.5, 54, 39.5, 60, 32.5, 60, 32.5, 54, 26.5, 54, 26.5, 60, 20, 60));
    } else if (k == 4) {
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(24, 17)];
        [b lineToPoint:NSMakePoint(50, 17)];
        [b curveToPoint:NSMakePoint(42, 60) controlPoint1:NSMakePoint(55, 34) controlPoint2:NSMakePoint(52, 53)];
        [b lineToPoint:NSMakePoint(39, 66)];
        [b lineToPoint:NSMakePoint(34, 60)];
        [b curveToPoint:NSMakePoint(17, 41) controlPoint1:NSMakePoint(26, 57) controlPoint2:NSMakePoint(20, 48)];
        [b lineToPoint:NSMakePoint(21, 34)];
        [b lineToPoint:NSMakePoint(31, 39)];
        [b lineToPoint:NSMakePoint(35, 39)];
        [b curveToPoint:NSMakePoint(24, 17) controlPoint1:NSMakePoint(33, 30) controlPoint2:NSMakePoint(26, 26)];
        [b closePath];
        PART(b);
        F_(dot_(32, 50, 2.3), eye);
        L_(44, 54, 48, 40, ink, 1.6);
    } else if (k == 3) {
        PART(rr_(27, 17, 18, 7, 2.5));
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(29, 24)];
        [b curveToPoint:NSMakePoint(36, 58) controlPoint1:NSMakePoint(18, 36) controlPoint2:NSMakePoint(27, 52)];
        [b curveToPoint:NSMakePoint(43, 24) controlPoint1:NSMakePoint(45, 52) controlPoint2:NSMakePoint(54, 36)];
        [b closePath];
        PART(b);
        PART(dot_(36, 61, 3.6));
        L_(36, 49, 41, 40, ink, 2);
    } else if (k == 1) {
        PART(rr_(22, 17, 28, 7, 2.5));
        PART(POLY(24, 24, 15, 53, 26, 40, 29, 58, 36, 41, 43, 58, 46, 40, 57, 53, 48, 24));
        PART(dot_(15, 55, 3.2)); PART(dot_(29, 60, 3.2)); PART(dot_(43, 60, 3.2)); PART(dot_(57, 55, 3.2));
    } else {
        PART(rr_(22, 17, 28, 7, 2.5));
        PART(rr_(34, 52, 4, 15, 1.2));
        PART(rr_(29.5, 58, 13, 4, 1.2));
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(25, 24)];
        [b curveToPoint:NSMakePoint(36, 46) controlPoint1:NSMakePoint(8, 44) controlPoint2:NSMakePoint(26, 58)];
        [b curveToPoint:NSMakePoint(47, 24) controlPoint1:NSMakePoint(46, 58) controlPoint2:NSMakePoint(64, 44)];
        [b closePath];
        PART(b);
    }
    PART(rr_(17, 9, 38, 9, 3));
#undef PART
#undef POLY
}
static void open_chess(void) {
    for (int i = 0; i < 12; i++) {
        int s = 72, white = i < 6;
        uint32_t *px = calloc((size_t)s * s, 4);
        CGContextRef cx = bgra_context(px, s, s);
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cx flipped:NO]];
        CGContextSetShadowWithColor(cx, CGSizeMake(0, -1.5), 2.5, [NSColor colorWithWhite:0 alpha:0.45].CGColor);
        CGContextBeginTransparencyLayer(cx, NULL);
        if (white) piece_(i, 0xF7F4EE, 0x2B2B30, 0x2B2B30);
        else piece_(i - 6, 0x3B3C43, 0x121215, 0xE9E9EE);
        CGContextEndTransparencyLayer(cx);
        [NSGraphicsContext restoreGraphicsState];
        CGContextRelease(cx);
        add([NSString stringWithFormat:@"chess.%d", i], T_IMAGE, s, s, 0, px, (size_t)s * s * 4);
        free(px);
    }
}

// ---- uygulama ve dosya ikonlari ----
static void page_(void) {
    double p[] = {28, 10, 100, 10, 100, 90, 78, 114, 28, 114}, f[] = {78, 114, 78, 90, 100, 90};
    shadow_(poly_(p, 5), 0xFFFFFF);
    G_(poly_(p, 5), 0xFFFFFF, 0xF1F2F5);
    F_(poly_(f, 3), 0xD5D8DE);
}
static void bin_(int full) {
    if (full) {
        shadow_(dot_(48, 102, 10), 0xF4F4F6);
        shadow_(dot_(66, 107, 12), 0xE7E9ED);
        shadow_(dot_(82, 101, 10), 0xF9F9FB);
        L_(60, 111, 72, 104, 0xB9BDC6, 2);
    }
    double body[] = {32, 98, 96, 98, 88, 14, 40, 14};
    shadow_(poly_(body, 4), 0xC9CDD4);
    G_(poly_(body, 4), 0xDFE2E7, 0xB2B7C0);
    for (int i = 0; i < 4; i++) L_(43 + i * 14, 88, 47 + i * 11.3, 24, 0x8E949E, 3.5);
    S_(rr_(28, 94, 72, 9, 4.5), 0x7D838D, 5);
    F_(rr_(28, 94, 72, 9, 4.5), 0xEDEFF2);
}
static void open_icons(void) {
    add_icon(@"finder", canvas_(^{
        tile_(0x58B5FF, 0x1766D4);
        shadow_(rr_(30, 74, 32, 16, 6), 0xD9ECFF);
        F_(rr_(28, 34, 72, 48, 9), 0xD9ECFF);
        G_(rr_(28, 34, 72, 42, 9), 0xFFFFFF, 0xE3F0FF);
    }));
    add_icon(@"apps", canvas_(^{
        tile_(0x9BA2AE, 0x555B66);
        static const uint32_t cs[9] = {0xFF6B5E, 0xFFC53D, 0x37D067, 0x3BA7FF, 0xC079F7, 0x5FD9E8, 0xFF9F45, 0xFFFFFF, 0xFF5C8A};
        for (int i = 0; i < 9; i++) F_(rr_(29 + (i % 3) * 25.5, 80 - (i / 3) * 25.5, 19, 19, 6), cs[i]);
    }));
    add_icon(@"notes", canvas_(^{
        tile_(0x3E968B, 0x1A4F49);
        shadow_(rr_(36, 24, 56, 80, 7), 0xFFFFFF);
        F_(rr_(44, 86, 30, 7, 3.5), 0x23635B);
        for (int i = 0; i < 4; i++) F_(rr_(44, 72 - i * 12, i == 3 ? 24 : 40, 5, 2.5), 0xBFCFCC);
    }));
    add_icon(@"calc", canvas_(^{
        tile_(0x4D4E55, 0x1D1E22);
        F_(rr_(28, 82, 72, 22, 6), 0xBFD8C6);
        F_(rr_(70, 88, 24, 10, 3), 0x3F5E48);
        for (int i = 0; i < 9; i++) F_(dot_(39 + (i % 3) * 25, 66 - (i / 3) * 20, 8), i % 3 == 2 ? 0xF39A2B : 0xDADBE0);
    }));
    add_icon(@"reminders", canvas_(^{
        tile_(0xFFAB5C, 0xE8611A);
        for (int i = 0; i < 3; i++) {
            double y = 88 - i * 24;
            if (i < 2) {
                F_(dot_(36, y, 9), 0xFFFFFF);
                L_(32, y, 35, y - 3.5, 0xE8611A, 3.2);
                L_(35, y - 3.5, 41, y + 4, 0xE8611A, 3.2);
            } else S_(dot_(36, y, 7.5), 0xFFFFFF, 3.2);
            F_(rr_(53, y - 4, i == 2 ? 32 : 46, 8, 4), 0xFFFFFF);
        }
    }));
    add_icon(@"clock", canvas_(^{
        tile_(0x7484FF, 0x3239B4);
        shadow_(dot_(64, 64, 40), 0xFFFFFF);
        for (int i = 0; i < 12; i++) {
            double a = i * M_PI / 6;
            L_(64 + 33 * cos(a), 64 + 33 * sin(a), 64 + 35.5 * cos(a), 64 + 35.5 * sin(a), i % 3 ? 0xB4B8C6 : 0x3A3F63, i % 3 ? 2 : 3.4);
        }
        L_(64, 64, 64, 90, 0x23253A, 4.6);
        L_(64, 64, 82, 72, 0x23253A, 4.6);
        F_(dot_(64, 64, 4.5), 0xFF7A3D);
    }));
    add_icon(@"photos", canvas_(^{
        tile_(0xA7E0FF, 0x3E93E0);
        [NSGraphicsContext saveGraphicsState];
        [tile_path() addClip];
        F_(dot_(86, 88, 13), 0xFFDB57);
        mountains_(10, 10, 108, 78, 0xF4FAFF, 0x3FAE72);
        [NSGraphicsContext restoreGraphicsState];
    }));
    add_icon(@"preview", canvas_(^{
        tile_(0xF6F7FA, 0xC6CCD6);
        shadow_(rr_(26, 36, 62, 60, 6), 0xFFFFFF);
        [NSGraphicsContext saveGraphicsState];
        [rr_(31, 41, 52, 50, 3) addClip];
        F_(rr_(31, 41, 52, 50, 0), 0x9AD6FF);
        F_(dot_(68, 78, 6), 0xFFDB57);
        mountains_(31, 41, 52, 36, 0xFFFFFF, 0x55B87E);
        [NSGraphicsContext restoreGraphicsState];
        L_(94, 38, 106, 26, 0x3C4250, 10);
        S_(dot_(82, 50, 17), 0x3C4250, 7);
        [[NSColor colorWithWhite:1 alpha:0.35] setFill];
        [dot_(82, 50, 14) fill];
    }));
    add_icon(@"textedit", canvas_(^{
        tile_(0xFFFDF5, 0xEADDB8);
        for (int i = 0; i < 4; i++) F_(rr_(30, 88 - i * 16, i == 3 ? 40 : 68, 4, 2), 0xCDBE94);
        pencil_(44, 26, 98, 80, 15);
    }));
    add_icon(@"freeform", canvas_(^{
        tile_(0xFFFFFF, 0xE6E8EF);
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(28, 46)];
        [b curveToPoint:NSMakePoint(66, 62) controlPoint1:NSMakePoint(38, 108) controlPoint2:NSMakePoint(56, 100)];
        [b curveToPoint:NSMakePoint(102, 76) controlPoint1:NSMakePoint(76, 22) controlPoint2:NSMakePoint(88, 30)];
        S_(b, 0x2F7BF6, 9);
        F_(dot_(94, 38, 9), 0xFF7A3D);
        S_(rr_(30, 26, 22, 16, 4), 0x23A55A, 5);
    }));
    add_icon(@"chess", canvas_(^{
        tile_(0xC79A6B, 0x6F4526);
        [NSGraphicsContext saveGraphicsState];
        [tile_path() addClip];
        [[NSColor colorWithWhite:1 alpha:0.12] setFill];
        NSRectFillUsingOperation(NSMakeRect(12, 64, 52, 52), NSCompositingOperationSourceOver);
        NSRectFillUsingOperation(NSMakeRect(64, 12, 52, 52), NSCompositingOperationSourceOver);
        NSAffineTransform *t = [NSAffineTransform transform];
        [t translateXBy:16 yBy:12];
        [t scaleBy:1.36];
        [t concat];
        piece_(4, 0xFBF7F0, 0x3A2413, 0x3A2413);
        [NSGraphicsContext restoreGraphicsState];
    }));
    add_icon(@"stickies", canvas_(^{
        tile_(0xDDE2E9, 0xAEB6C2);
        shadow_(rr_(48, 42, 52, 52, 5), 0xFF9DB0);
        shadow_(rr_(28, 30, 56, 56, 5), 0xFFE36B);
        for (int i = 0; i < 3; i++) F_(rr_(37, 70 - i * 12, i == 2 ? 24 : 38, 4.5, 2), 0xC9A92A);
    }));
    add_icon(@"activity", canvas_(^{
        tile_(0x34353B, 0x101114);
        for (int i = 0; i < 5; i++) {
            L_(28 + i * 18, 24, 28 + i * 18, 104, 0x3D3F47, 1.2);
            L_(24, 28 + i * 18, 104, 28 + i * 18, 0x3D3F47, 1.2);
        }
        NSBezierPath *b = [NSBezierPath bezierPath];
        double p[] = {22, 58, 42, 58, 50, 44, 60, 96, 72, 32, 80, 64, 86, 58, 106, 58};
        [b moveToPoint:NSMakePoint(p[0], p[1])];
        for (int i = 1; i < 8; i++) [b lineToPoint:NSMakePoint(p[2 * i], p[2 * i + 1])];
        S_(b, 0x3DDC84, 5.5);
    }));
    add_icon(@"terminal", canvas_(^{
        tile_(0x43454D, 0x15161A);
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(32, 88)];
        [b lineToPoint:NSMakePoint(52, 70)];
        [b lineToPoint:NSMakePoint(32, 52)];
        S_(b, 0x7CE38B, 8);
        L_(62, 50, 88, 50, 0xF2F3F5, 8);
    }));
    add_icon(@"settings", canvas_(^{
        tile_(0xB3B7C0, 0x656A75);
        gear_(64, 64, 42, 34, 10, 0xF1F2F4);
        F_(dot_(64, 64, 27), 0x82878F);
        F_(dot_(64, 64, 20), 0xF1F2F4);
        F_(dot_(64, 64, 9), 0x6F747E);
    }));

    add_icon(@"browser", canvas_(^{ // yerkure ve imlec
        tile_(0x5FE0CF, 0x1279B4);
        shadow_(dot_(62, 66, 38), 0xFFFFFF);
        [NSGraphicsContext saveGraphicsState];
        [dot_(62, 66, 38) addClip];
        for (int i = -1; i <= 1; i++) L_(20, 66 + i * 19, 104, 66 + i * 19, 0x1F8FB5, 3.4);
        L_(62, 20, 62, 110, 0x1F8FB5, 3.4);
        S_([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(43, 28, 38, 76)], 0x1F8FB5, 3.4);
        [NSGraphicsContext restoreGraphicsState];
        double p[] = {70, 62, 104, 48, 89, 42, 82, 27};
        NSBezierPath *ok = poly_(p, 4);
        ok.lineJoinStyle = NSLineJoinStyleRound;
        S_(ok, 0xFFFFFF, 9);
        F_(ok, 0xFF7A3D);
        S_(ok, 0xFF7A3D, 2);
    }));
    add_icon(@"store", canvas_(^{ // alisveris cantasi ve asagi ok
        tile_(0x8C7BFF, 0x4B36C9);
        NSBezierPath *kulp = [NSBezierPath bezierPath];
        [kulp moveToPoint:NSMakePoint(49, 84)];
        [kulp curveToPoint:NSMakePoint(79, 84) controlPoint1:NSMakePoint(49, 110) controlPoint2:NSMakePoint(79, 110)];
        S_(kulp, 0xE7E3FF, 6);
        shadow_(rr_(32, 26, 64, 60, 11), 0xFFFFFF);
        L_(64, 74, 64, 44, 0x6A55E8, 7);
        L_(64, 42, 51, 55, 0x6A55E8, 7);
        L_(64, 42, 77, 55, 0x6A55E8, 7);
    }));
    add_icon(@"appimage", canvas_(^{ // kutu: tek dosyalik uygulama paketi
        tile_(0xF7F8FA, 0xC5CBD6);
        double sol[] = {30, 82, 64, 66, 64, 26, 30, 42}, sag[] = {98, 82, 64, 66, 64, 26, 98, 42}, ust[] = {30, 82, 64, 98, 98, 82, 64, 66};
        double bant[] = {42.5, 88, 76.5, 72, 86, 76.4, 52, 92.4}, bant2[] = {76.5, 72, 86, 76.4, 86, 64, 76.5, 59.6};
        shadow_(poly_(sol, 4), 0xD08F42);
        F_(poly_(sag, 4), 0xB87630);
        F_(poly_(sol, 4), 0xD69A50);
        F_(poly_(ust, 4), 0xF1C07E);
        F_(poly_(bant, 4), 0xFBE3BF);
        F_(poly_(bant2, 4), 0xE2B476);
    }));

    add_icon(@"winexe", canvas_(^{ // Windows programi: baslik cubugu ve calistir oku olan pencere
        tile_(0x5B6CF0, 0x2F3FB8);
        shadow_(rr_(24, 28, 80, 68, 9), 0xF4F6FB);
        F_(rr_(24, 28, 80, 68, 9), 0xF4F6FB);
        F_(rr_(24, 80, 80, 16, 9), 0xCBD3EE);
        F_(rr_(24, 80, 80, 8, 0), 0xCBD3EE);
        F_(rr_(86, 85, 12, 6, 3), 0x7C88C4);
        F_(rr_(70, 85, 12, 6, 3), 0x9DA8D8);
        double ok[] = {54, 72, 54, 38, 82, 55};
        F_(poly_(ok, 3), 0x3B4BD0);
    }));

    add_icon(@"destek", canvas_(^{ // konusma balonu ve soru isareti
        tile_(0x4FC3FF, 0x0A6BE0);
        double uc[] = {44, 44, 40, 22, 66, 40};
        NSBezierPath *b = rr_(24, 38, 80, 62, 24);
        [b appendBezierPath:poly_(uc, 3)];
        b.windingRule = NSWindingRuleNonZero;
        shadow_(rr_(24, 38, 80, 62, 24), 0xFFFFFF);
        F_(poly_(uc, 3), 0xFFFFFF);
        NSBezierPath *s = [NSBezierPath bezierPath];
        [s moveToPoint:NSMakePoint(53, 79)];
        [s curveToPoint:NSMakePoint(75, 78) controlPoint1:NSMakePoint(54, 93) controlPoint2:NSMakePoint(75, 92)];
        [s curveToPoint:NSMakePoint(64, 62) controlPoint1:NSMakePoint(75, 69) controlPoint2:NSMakePoint(64, 70)];
        S_(s, 0x1173E6, 7);
        F_(dot_(64, 51, 4.6), 0x1173E6);
    }));

    add_icon(@"folder", canvas_(^{
        shadow_(rr_(14, 84, 44, 24, 8), 0xD98F26);
        shadow_(rr_(12, 22, 104, 80, 10), 0xD98F26);
        shadow_(rr_(12, 20, 104, 72, 10), 0xF2AE3C);
        G_(rr_(12, 20, 104, 72, 10), 0xFFCF6E, 0xF2AE3C);
    }));
    add_icon(@"doc", canvas_(^{
        page_();
        for (int i = 0; i < 6; i++) F_(rr_(40, 82 - i * 11, i == 5 ? 26 : 48, 4, 2), 0xBFC4CD);
    }));
    add_icon(@"imgdoc", canvas_(^{
        page_();
        [NSGraphicsContext saveGraphicsState];
        [rr_(38, 28, 52, 44, 3) addClip];
        F_(rr_(38, 28, 52, 44, 0), 0x9AD6FF);
        F_(dot_(76, 60, 6), 0xFFDB57);
        mountains_(38, 28, 52, 32, 0xFFFFFF, 0x55B87E);
        [NSGraphicsContext restoreGraphicsState];
    }));
    add_icon(@"exec", canvas_(^{
        shadow_(rr_(16, 22, 96, 84, 12), 0x1C1D21);
        G_(rr_(16, 22, 96, 84, 12), 0x3E4048, 0x1C1D21);
        NSBezierPath *b = [NSBezierPath bezierPath];
        [b moveToPoint:NSMakePoint(32, 82)];
        [b lineToPoint:NSMakePoint(46, 68)];
        [b lineToPoint:NSMakePoint(32, 54)];
        S_(b, 0x7CE38B, 6);
        L_(56, 52, 76, 52, 0xF2F3F5, 6);
    }));
    add_icon(@"trash", canvas_(^{ bin_(0); }));
    add_icon(@"trashfull", canvas_(^{ bin_(1); }));
    add_icon(@"computer", canvas_(^{
        shadow_(rr_(20, 38, 88, 64, 8), 0x2A2C32);
        G_(rr_(25, 43, 78, 54, 4), 0x6FB9FF, 0x2B6BD0);
        double p[] = {8, 36, 120, 36, 112, 26, 16, 26};
        shadow_(poly_(p, 4), 0xC9CDD4);
        F_(rr_(52, 32, 24, 4, 2), 0x9AA0AA);
    }));
    add_icon(@"user", canvas_(^{ // sistem arkasina gri daire cizer (avatar()); burada yalnizca silüet
        [NSGraphicsContext saveGraphicsState];
        [dot_(64, 72, 63) addClip];
        F_(dot_(64, 86, 19), 0xF7F8FA);
        F_([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(22, -14, 84, 78)], 0xF7F8FA);
        [NSGraphicsContext restoreGraphicsState];
    }));
    add_icon(@"caution", canvas_(^{
        double p[] = {64, 108, 14, 22, 114, 22};
        NSBezierPath *t = poly_(p, 3);
        t.lineJoinStyle = NSLineJoinStyleRound;
        shadow_(t, 0xF2B91F);
        S_(t, 0xF2B91F, 12);
        F_(t, 0xF7C83A);
        F_(rr_(59.5, 50, 9, 34, 4.5), 0x3B2E05);
        F_(dot_(64, 37, 5.5), 0x3B2E05);
    }));
}

// ---- simgeler: 24x24 izgara, y asagi. Katmanlar '|' ile ayrilir;
//      s cizgi, f dolgu, c silerek cizgi, k silerek dolgu. O daire, R yuvarlak kutu, A yay, G disli
static const char *const SYMS[][2] = {
    {"search", "s O 10.5 10.5 6.5 M 15.5 15.5 L 20.5 20.5"},
    {"cc", "s R 3 4.5 18 6.5 3.2 R 3 13 18 6.5 3.2|f O 16.8 7.75 2.2 O 7.2 16.25 2.2"},
    {"left", "s M 14.5 5 L 8 12 L 14.5 19"},
    {"right", "s M 9.5 5 L 16 12 L 9.5 19"},
    {"down", "s M 5 9 L 12 16 L 19 9"},
    {"up", "s M 5 15 L 12 8 L 19 15"},
    {"grid", "s R 4 4 7 7 1.8 R 13 4 7 7 1.8 R 4 13 7 7 1.8 R 13 13 7 7 1.8"},
    {"list", "s M 9.5 6 L 20 6 M 9.5 12 L 20 12 M 9.5 18 L 20 18|f O 5 6 1.4 O 5 12 1.4 O 5 18 1.4"},
    {"folder", "s M 3.5 7 Q 3.5 5.5 5 5.5 L 9.5 5.5 L 11.5 8 L 19 8 Q 20.5 8 20.5 9.5 L 20.5 17 Q 20.5 18.5 19 18.5 L 5 18.5 Q 3.5 18.5 3.5 17 Z"},
    {"doc", "s M 6.5 3.5 L 13.5 3.5 L 18.5 8.5 L 18.5 20.5 L 6.5 20.5 Z M 13 4 L 13 9 L 18 9"},
    {"doctext", "s M 6.5 3.5 L 13.5 3.5 L 18.5 8.5 L 18.5 20.5 L 6.5 20.5 Z M 13 4 L 13 9 L 18 9 M 9.5 13 L 15.5 13 M 9.5 16.5 L 15.5 16.5"},
    {"trash", "s M 4.5 6.5 L 19.5 6.5 M 9.5 6 L 9.5 4 L 14.5 4 L 14.5 6 M 6.5 7 L 7.5 20.5 L 16.5 20.5 L 17.5 7 M 10.2 10.5 L 10.4 17 M 13.8 10.5 L 13.6 17"},
    {"desktop", "s R 2.5 4.5 19 15 2.5|f R 6 15.3 12 2 1"},
    {"drive", "s R 2.5 7.5 19 9.5 2.5|f O 17.5 12.3 1.3"},
    {"download", "s O 12 12 9 M 12 7 L 12 15.5 M 8.5 12.5 L 12 16 L 15.5 12.5"},
    {"clock", "s O 12 12 9 M 12 7 L 12 12 L 15.5 14"},
    {"gear", "f G 12 12 10.5 8.3 8|k O 12 12 3.4"},
    {"brush", "f M 15 3.5 L 20.5 9 L 12.5 17 L 7 11.5 Z M 6 13 L 11 18 Q 9 21.5 3.5 20.5 Q 6 18 6 13 Z"},
    {"photo", "s R 3 4.5 18 15 2.5 M 4 17.5 L 10 11.5 L 14 15.5 L 16 13.5 L 20 17.5|f O 15.8 9 1.7"},
    {"wall", "s R 3 8 14 11.5 2 M 7 7.5 L 7 5.5 Q 7 4.5 8 4.5 L 20 4.5 Q 21 4.5 21 5.5 L 21 15 Q 21 16 20 16 L 17.5 16 M 4 17.5 L 8.5 13 L 12 16.5"},
    {"display", "f O 12 12 4.2|s M 12 2.5 L 12 4.5 M 12 19.5 L 12 21.5 M 2.5 12 L 4.5 12 M 19.5 12 L 21.5 12 M 5.3 5.3 L 6.7 6.7 M 17.3 17.3 L 18.7 18.7 M 5.3 18.7 L 6.7 17.3 M 17.3 6.7 L 18.7 5.3"},
    {"keyboard", "s R 2.5 6 19 12.5 2.5 M 8.5 15 L 15.5 15|f O 6.5 9.8 1 O 10 9.8 1 O 14 9.8 1 O 17.5 9.8 1 O 6.5 12.6 1 O 10 12.6 1 O 14 12.6 1 O 17.5 12.6 1"},
    {"globe", "s O 12 12 9 M 3 12 L 21 12 M 12 3 C 7.5 7.5 7.5 16.5 12 21 M 12 3 C 16.5 7.5 16.5 16.5 12 21"},
    {"person", "f O 12 7.5 4.2 M 4 21 C 4 15.5 7.5 13.5 12 13.5 C 16.5 13.5 20 15.5 20 21 Z"},
    {"lock", "f R 5 10.5 14 10.5 2.5|s M 8 10.5 L 8 7.5 C 8 2.5 16 2.5 16 7.5 L 16 10.5"},
    {"moon", "f M 19.5 14.5 C 17.5 19 13 21.5 8.5 20 C 3.5 18 2 12 4.5 7.5 C 6 5 8 3.8 10.5 3.5 C 9 9 13.5 15 19.5 14.5 Z"},
    {"sunmin", "f O 12 12 3.2|s M 12 5 L 12 5.4 M 12 18.6 L 12 19 M 5 12 L 5.4 12 M 18.6 12 L 19 12 M 7 7 L 7.3 7.3 M 16.7 16.7 L 17 17 M 7 17 L 7.3 16.7 M 16.7 7.3 L 17 7"},
    {"plus", "s M 12 5 L 12 19 M 5 12 L 19 12"},
    {"compose", "s M 11 5 L 6 5 Q 4.5 5 4.5 6.5 L 4.5 18 Q 4.5 19.5 6 19.5 L 17.5 19.5 Q 19 19.5 19 18 L 19 13 M 17.5 3.5 L 20.5 6.5 L 12.5 14.5 L 9 15 L 9.5 11.5 Z"},
    {"xmark", "s M 6.5 6.5 L 17.5 17.5 M 17.5 6.5 L 6.5 17.5"},
    {"minus", "s M 5 12 L 19 12"},
    {"zoom", "s M 14 4.5 L 19.5 4.5 L 19.5 10 M 19 5 L 13.5 10.5 M 10 19.5 L 4.5 19.5 L 4.5 14 M 5 19 L 10.5 13.5"},
    {"check", "s M 5 12.5 L 10 17.5 L 19 6.5"},
    {"checkfill", "f O 12 12 10|c M 7 12.2 L 10.5 15.7 L 17 8.5"},
    {"circle", "s O 12 12 8.5"},
    {"bell", "f M 12 3 C 8.5 3 6 5.8 6 10 L 6 15 L 4 17.5 L 20 17.5 L 18 15 L 18 10 C 18 5.8 15.5 3 12 3 Z O 12 20 2"},
    {"info", "f O 12 12 10|c M 12 11 L 12 17 M 12 7.3 L 12 7.4"},
    {"access", "s O 12 12 9.5 M 7 10 L 17 10 M 12 10 L 12 14.5 M 9 18.5 L 12 14.5 L 15 18.5|f O 12 6.8 1.6"},
    {"dock", "s R 3 3.5 18 17 2.5|f R 6 15 12 2.5 1"},
    {"calendar", "s R 4 5 16 15.5 2.5 M 4 10 L 20 10 M 8.5 3 L 8.5 7 M 15.5 3 L 15.5 7"},
    {"sidebar", "s R 3 4.5 18 15 2.5 M 9 4.5 L 9 19.5"},
    {"power", "s M 12 3 L 12 11 A 12 13 8 -55 235"},
    {"restart", "s A 12 12.5 8 0 270 M 11 2 L 14 4.5 L 11 7"},
    {"sleep", "s M 3 5.5 L 3 19 M 3 15.5 L 21 15.5 L 21 19 M 9 15.5 L 9 10.5 L 17 10.5 Q 21 10.5 21 15.5|f O 6 12.3 2"},
    {"eraser", "s M 14.5 4.5 L 20 10 L 11.5 18.5 L 8 18.5 L 4 14.5 Z M 9 10 L 14.5 15.5 M 8 20.8 L 20 20.8"},
    {"pencil", "s M 4 20 L 5.2 15.2 L 15.5 4.9 Q 17 3.5 18.5 4.9 L 19.1 5.5 Q 20.5 7 19.1 8.5 L 8.8 18.8 Z M 13.5 7 L 17 10.5"},
    {"save", "s M 12 3 L 12 14 M 7.5 10 L 12 14.5 L 16.5 10 M 4.5 15 L 4.5 19.5 L 19.5 19.5 L 19.5 15"},
    {"share", "s M 12 14 L 12 3.5 M 8 7 L 12 3 L 16 7 M 8 10 L 5.5 10 L 5.5 20.5 L 18.5 20.5 L 18.5 10 L 16 10"},
    {"more", "s O 12 12 9.5|f O 7.5 12 1.5 O 12 12 1.5 O 16.5 12 1.5"},
    {"play", "f M 7 4.5 L 20 12 L 7 19.5 Z"},
    {"pause", "f R 6.5 5 4 14 1.2 R 13.5 5 4 14 1.2"},
    {"stop", "f R 6 6 12 12 2"},
    {"wifi", "s A 12 19 14 225 315 A 12 19 9.5 225 315 A 12 19 5 225 315|f O 12 19 1.6"},
    {"apps", "f R 3.5 3.5 4.6 4.6 1.2 R 9.7 3.5 4.6 4.6 1.2 R 15.9 3.5 4.6 4.6 1.2 R 3.5 9.7 4.6 4.6 1.2 R 9.7 9.7 4.6 4.6 1.2 R 15.9 9.7 4.6 4.6 1.2 R 3.5 15.9 4.6 4.6 1.2 R 9.7 15.9 4.6 4.6 1.2 R 15.9 15.9 4.6 4.6 1.2"},
    {"clipboard", "s R 5 5 14 16 2.5 M 9 12 L 15 12 M 9 16 L 15 16|f R 8.5 3 7 4 1.5"},
    {"scissors", "s O 6 7 2.8 O 6 17 2.8 M 8.4 8.5 L 20 17 M 8.4 15.5 L 20 7"},
    {"copy", "s R 8.5 8.5 11.5 12 2 M 15.5 5.5 L 15.5 5 Q 15.5 3.5 14 3.5 L 5.5 3.5 Q 4 3.5 4 5 L 4 15 Q 4 16.5 5.5 16.5"},
    {"warning", "f M 12 3 L 22.5 20.5 L 1.5 20.5 Z|c M 12 9 L 12 14.5 M 12 17.4 L 12 17.5"},
    {"home", "s M 3 11.5 L 12 4 L 21 11.5 M 5.5 10 L 5.5 20 L 18.5 20 L 18.5 10"},
    {"cpu", "s R 6.5 6.5 11 11 2 M 9.5 3 L 9.5 6 M 14.5 3 L 14.5 6 M 9.5 18 L 9.5 21 M 14.5 18 L 14.5 21 M 3 9.5 L 6 9.5 M 3 14.5 L 6 14.5 M 18 9.5 L 21 9.5 M 18 14.5 L 21 14.5"},
    {"memory", "s R 2.5 8 19 8.5 1.5 M 6 16.5 L 6 19 M 10 16.5 L 10 19 M 14 16.5 L 14 19 M 18 16.5 L 18 19 M 7.5 11 L 7.5 13.5 M 12 11 L 12 13.5 M 16.5 11 L 16.5 13.5"},
    {"timer", "s O 12 13.5 8 M 12 13.5 L 12 9 M 9.5 2.5 L 14.5 2.5 M 12 2.5 L 12 5"},
    {"stopwatch", "s O 12 13.5 8 M 12 13.5 L 15.5 10 M 10 2.5 L 14 2.5 M 18.5 6 L 17 7.5"},
    {"note", "s R 4 4 16 16 2.5 M 8 9 L 16 9 M 8 12.5 L 16 12.5 M 8 16 L 12 16"},
    {"apprect", "s R 3 4.5 18 15 2.5 M 3 9.5 L 21 9.5|f O 6 7 1 O 9 7 1"},
    {"mission", "s R 2.5 4.5 8.5 6.5 1.5 R 13 4.5 8.5 6.5 1.5 R 6 13.5 12 6.5 1.5"},
    {"camera", "f M 3 8 Q 3 7 4 7 L 8 7 L 9.5 4.5 L 14.5 4.5 L 16 7 L 20 7 Q 21 7 21 8 L 21 18.5 Q 21 19.5 20 19.5 L 4 19.5 Q 3 19.5 3 18.5 Z|k O 12 13 4|f O 12 13 2.2"},
    {"pointer", "f M 6 3 L 19 13 L 12.8 13.4 L 16 20 L 13 21.3 L 10 14.8 L 6 18.5 Z"},
    {"textsize", "s M 2.5 18.5 L 7.5 6 L 12.5 18.5 M 4.5 14 L 10.5 14 M 13.5 18.5 L 17.5 10 L 21.5 18.5 M 15 15.5 L 20 15.5"},
    {"undo", "s M 8.5 4.5 L 3.5 9.5 L 8.5 14.5 M 4 9.5 L 14 9.5 Q 20.5 9.5 20.5 16 L 20.5 19.5"},
    {"eye", "s M 2.5 12 C 6 6 18 6 21.5 12 C 18 18 6 18 2.5 12 Z O 12 12 3"},
    {"star", "f M 12 3 L 14.7 8.9 L 21 9.6 L 16.3 13.9 L 17.6 20.2 L 12 17 L 6.4 20.2 L 7.7 13.9 L 3 9.6 L 9.3 8.9 Z"},
    {"logout", "s M 11 4 L 5 4 L 5 20 L 11 20 M 15.5 7.5 L 20 12 L 15.5 16.5 M 9 12 L 19.5 12"},
    {"antenna", "f O 12 12 2.2|s A 12 12 5.5 140 220 A 12 12 5.5 -40 40 A 12 12 9.5 145 215 A 12 12 9.5 -35 35"},
    {"net", "s O 12 5 2.6 O 5 18.5 2.6 O 19 18.5 2.6 M 12 7.6 L 12 12 M 5 16 L 5 12 L 19 12 L 19 16"},
    {"battery", "s R 2.5 7.5 17 9 2.5 M 21.5 10.5 L 21.5 13.5|f R 4.5 9.5 10 5 1"},
    {"wave", "s M 3.5 10.5 L 3.5 13.5 M 7.5 7 L 7.5 17 M 11.5 3.5 L 11.5 20.5 M 15.5 8 L 15.5 16 M 19.5 10 L 19.5 14"},
    {"sparkles", "f M 10 3 Q 11 9 17 10.5 Q 11 12 10 18 Q 9 12 3 10.5 Q 9 9 10 3 Z M 17.5 13 Q 18 16 21 17 Q 18 18 17.5 21 Q 17 18 14 17 Q 17 16 17.5 13 Z"},
    {"speaker", "f M 3.5 9 L 7.5 9 L 12.5 4.5 L 12.5 19.5 L 7.5 15 L 3.5 15 Z|s A 12 12 4.5 -45 45 A 12 12 8.5 -45 45"},
    {"hourglass", "s M 6 3 L 18 3 M 6 21 L 18 21 M 7.5 3 C 7.5 9 12 10 12 12 C 12 14 7.5 15 7.5 21 M 16.5 3 C 16.5 9 12 10 12 12 C 12 14 16.5 15 16.5 21"},
    {"hand", "f R 6.5 11 12 10.5 5 R 7 5 2.6 8 1.3 R 10 3 2.6 10 1.3 R 13 3.5 2.6 10 1.3 R 16 5 2.6 9 1.3 R 3.5 11 3 6 1.5"},
    {"key", "s O 8 8.5 4.8 M 11.5 12 L 20 20.5 M 16.5 17 L 19 14.5 M 14 14.5 L 16 12.5"},
    {"users", "f O 9 8 3.5 M 2.5 19.5 C 2.5 15 5 13 9 13 C 13 13 15.5 15 15.5 19.5 Z O 17 9 2.8 M 16.8 13 C 20 13 21.8 15 21.8 18.5 L 17.3 18.5 C 17.3 16 17.2 14.3 16.8 13 Z"},
    {"at", "s O 12 12 4 M 16 8 L 16 13.5 C 16 17 21 17 21 12 C 21 6.8 17 3 12 3 C 7 3 3 7 3 12 C 3 17 7 21 12 21 C 14.2 21 15.8 20.4 17.2 19.4"},
    {"game", "f R 2.5 7.5 19 10.5 5.2|c M 6.5 12.7 L 10.5 12.7 M 8.5 10.7 L 8.5 14.7|k O 15.3 14 1.3 O 17.7 11.5 1.3"},
    {"card", "s R 2.5 5.5 19 13 2.5 M 6 15 L 10 15|f R 2.5 8.5 19 2.8 0"},
    {"mouse", "s R 7 3 10 18 5 M 12 6.5 L 12 10"},
    {"tap", "s M 9 13 L 9 5.5 C 9 3.5 12 3.5 12 5.5 L 12 11 L 17 12 Q 19 12.5 18.7 14.5 L 17.8 20.5 L 11 20.5 L 6.5 15.2 C 5.5 14 7.3 12.5 8.5 13.5 L 9 13.9"},
    {"printer", "f R 3.5 9 17 8.5 2|s M 7 8.5 L 7 3.5 L 17 3.5 L 17 8.5|k R 7.5 14 9 5.5 0|s R 7 14 10 6.5 0.5"},
    {"sync", "s A 12 12 8 190 330 A 12 12 8 10 150 M 17 4.5 L 19.2 8 L 15 8.5 M 7 19.5 L 4.8 16 L 9 15.5"},
    {"airdrop", "f O 12 12 2.2|s O 12 12 5.5 O 12 12 9.5"},
    {"listr", "s R 3 4 18 16 2.5 M 7.5 9 L 16.5 9 M 7.5 12.5 L 16.5 12.5 M 7.5 16 L 13 16"},
    {"calclock", "s M 19 11 L 19 7 Q 19 5.5 17.5 5.5 L 5.5 5.5 Q 4 5.5 4 7 L 4 18 Q 4 19.5 5.5 19.5 L 11 19.5 M 4 10 L 19 10 M 8 3.5 L 8 7 M 15 3.5 L 15 7 O 16.5 16.5 4.5 M 16.5 14.5 L 16.5 16.5 L 18 17.5"},
    {"backup", "s A 12.5 12 8 -160 140 M 4 4.5 L 4.8 9.2 L 9.5 8.5 M 12.5 7.5 L 12.5 12 L 15.5 14"},
    {"reset", "s A 12 12.5 8 -90 180 M 13 2 L 10 4.5 L 13 7"},
    {"extdrive", "f R 3.5 6.5 17 11 3|k O 7 14.5 1.2 R 10 14 7 1 0.5"},
    {"shield", "f M 12 2.5 L 20 5.5 L 20 11.5 C 20 16.5 16.5 20 12 21.8 C 7.5 20 4 16.5 4 11.5 L 4 5.5 Z|k R 8.5 11 7 6 1|c M 10 11 L 10 9.5 C 10 7 14 7 14 9.5 L 14 11"},
    {"updown", "s M 8 9.5 L 12 5.5 L 16 9.5 M 8 14.5 L 12 18.5 L 16 14.5"},
};

static double num_(const char **p) {
    char *end;
    double v = strtod(*p, &end);
    *p = end;
    return v;
}
static void sym_draw(CGContextRef cx, const char *spec) {
    const char *p = spec;
    while (*p) {
        char mode = *p++;
        CGMutablePathRef path = CGPathCreateMutable();
        while (*p && *p != '|') {
            if (*p == ' ') { p++; continue; }
            char cmd = *p++;
            double v[6];
            int n = cmd == 'Z' ? 0 : cmd == 'M' || cmd == 'L' ? 2 : cmd == 'O' ? 3 : cmd == 'Q' ? 4 : cmd == 'R' || cmd == 'A' || cmd == 'G' ? 5 : 6;
            for (int i = 0; i < n; i++) v[i] = num_(&p);
            switch (cmd) {
            case 'M': CGPathMoveToPoint(path, NULL, v[0], v[1]); break;
            case 'L': CGPathAddLineToPoint(path, NULL, v[0], v[1]); break;
            case 'Q': CGPathAddQuadCurveToPoint(path, NULL, v[0], v[1], v[2], v[3]); break;
            case 'C': CGPathAddCurveToPoint(path, NULL, v[0], v[1], v[2], v[3], v[4], v[5]); break;
            case 'Z': CGPathCloseSubpath(path); break;
            case 'O': CGPathAddEllipseInRect(path, NULL, CGRectMake(v[0] - v[2], v[1] - v[2], 2 * v[2], 2 * v[2])); break;
            case 'R': {
                double r = fmin(v[4], fmin(v[2], v[3]) / 2);
                CGPathAddRoundedRect(path, NULL, CGRectMake(v[0], v[1], v[2], v[3]), r, r);
                break;
            }
            case 'A': {
                double a0 = v[3] * M_PI / 180, a1 = v[4] * M_PI / 180;
                CGPathMoveToPoint(path, NULL, v[0] + v[2] * cos(a0), v[1] + v[2] * sin(a0));
                CGPathAddArc(path, NULL, v[0], v[1], v[2], a0, a1, false);
                break;
            }
            case 'G': {
                int teeth = (int)v[4];
                for (int i = 0; i < teeth * 4; i++) {
                    double a = 2 * M_PI * (i + 0.5) / (teeth * 4), r = (i % 4 == 1 || i % 4 == 2) ? v[2] : v[3];
                    if (i) CGPathAddLineToPoint(path, NULL, v[0] + r * cos(a), v[1] + r * sin(a));
                    else CGPathMoveToPoint(path, NULL, v[0] + r * cos(a), v[1] + r * sin(a));
                }
                CGPathCloseSubpath(path);
                break;
            }
            default: fprintf(stderr, "simge komutu: %c\n", cmd); exit(1);
            }
        }
        CGContextSetBlendMode(cx, mode == 'c' || mode == 'k' ? kCGBlendModeClear : kCGBlendModeNormal);
        CGContextAddPath(cx, path);
        if (mode == 's' || mode == 'c') CGContextStrokePath(cx);
        else CGContextFillPath(cx);
        CGPathRelease(path);
        if (*p == '|') p++;
    }
    CGContextSetBlendMode(cx, kCGBlendModeNormal);
}
static void open_symbol(NSString *alias, int pt) {
    const char *spec = NULL;
    for (unsigned i = 0; i < sizeof SYMS / sizeof SYMS[0]; i++)
        if (!strcmp(SYMS[i][0], alias.UTF8String)) spec = SYMS[i][1];
    if (!spec) { fprintf(stderr, "simge tanimsiz: %s\n", alias.UTF8String); exit(1); }
    int s = (int)lround(pt * 1.25);
    uint8_t *a = calloc((size_t)s * s, 1);
    CGContextRef cx = CGBitmapContextCreate(a, s, s, 8, s, NULL, (CGBitmapInfo)kCGImageAlphaOnly);
    CGContextTranslateCTM(cx, 0, s);
    CGContextScaleCTM(cx, s / 24.0, -s / 24.0);
    CGContextSetLineCap(cx, kCGLineCapRound);
    CGContextSetLineJoin(cx, kCGLineJoinRound);
    CGContextSetLineWidth(cx, 2.0);
    sym_draw(cx, spec);
    CGContextRelease(cx);
    add([NSString stringWithFormat:@"s.%@.%d", alias, pt], T_MASK, s, s, 0, a, (size_t)s * s);
    free(a);
}

// ---- imlecler (y asagi) ----
static void open_cursor(NSString *id_, int w, int h, int hx, int hy, void (^draw)(void)) {
    NSImage *img = [NSImage imageWithSize:NSMakeSize(w, h) flipped:YES drawingHandler:^BOOL(NSRect r) { draw(); return YES; }];
    uint32_t *px = render_image(img, w, h);
    add([NSString stringWithFormat:@"cur.%@", id_], T_CURSOR, w, h, (uint32_t)(hx | hy << 16), px, (size_t)w * h * 4);
    free(px);
}
static void open_cursors(void) {
    open_cursor(@"arrow", 20, 28, 2, 2, ^{
        double p[] = {2, 2, 2, 22, 6.8, 17.6, 10.2, 25.2, 13.6, 23.7, 10.3, 16.2, 17, 16.2};
        NSBezierPath *b = poly_(p, 7);
        S_(b, 0xFFFFFF, 3.2);
        F_(b, 0x111113);
    });
    open_cursor(@"ibeam", 14, 26, 7, 13, ^{
        for (int k = 0; k < 2; k++) {
            uint32_t c = k ? 0x111113 : 0xFFFFFF;
            double w = k ? 1.5 : 3.6;
            L_(7, 5, 7, 21, c, w);
            L_(3.5, 3.6, 7, 5, c, w); L_(7, 5, 10.5, 3.6, c, w);
            L_(3.5, 22.4, 7, 21, c, w); L_(7, 21, 10.5, 22.4, c, w);
        }
    });
    open_cursor(@"hand", 24, 28, 10, 2, ^{
        NSArray *parts = @[rr_(7.5, 2.5, 5, 17, 2.5), rr_(12, 9, 4.5, 10, 2.2), rr_(16, 10.5, 4.5, 9, 2.2),
                           rr_(3, 14, 6, 5, 2.5), rr_(6.5, 13, 14, 12.5, 5)];
        for (NSBezierPath *b in parts) S_(b, 0x111113, 3);
        for (NSBezierPath *b in parts) F_(b, 0xFFFFFF);
        L_(12.3, 11, 12.3, 16, 0x9A9DA6, 0.8);
        L_(16.3, 12, 16.3, 16.5, 0x9A9DA6, 0.8);
    });
}

// ---- yazi tipleri ----
// yerlesimin ayni kalmasi icin satir olculeri sistem yazi tipininkiyle ayni tutulur (yalnizca sayilar)
static void open_metrics(int *asc, int *desc, int *lineh) {
    NSFont *ref = o_mono ? [NSFont monospacedSystemFontOfSize:o_nominal weight:NSFontWeightRegular]
                         : [NSFont systemFontOfSize:o_nominal];
    CTFontRef f = (__bridge CTFontRef)ref;
    *asc = (int)lround(CTFontGetAscent(f));
    *desc = (int)lround(CTFontGetDescent(f));
    *lineh = *asc + *desc + (int)lround(CTFontGetLeading(f));
}
// acik yazi tiplerinde bulunmayan tus ve ok isaretleri: 1000 birimlik kare, taban cizgisi y=0. Donus: ilerleme (px) ya da -1
static double open_glyph(CGContextRef cx, unichar c, double size, double x, double y, int bold) {
    const char *spec = NULL;
    double adv = 880;
    switch (c) {
    case 0x2318: break; // komut isareti asagida
    case 0x2325: spec = "s M 80 620 L 300 620 L 580 80 L 800 80 M 520 620 L 800 620"; break;
    case 0x21E7: spec = "s M 440 720 L 760 400 L 600 400 L 600 80 L 280 80 L 280 400 L 120 400 Z"; break;
    case 0x2303: spec = "s M 170 430 L 420 690 L 670 430"; adv = 840; break;
    case 0x232B: spec = "s M 300 620 L 830 620 L 830 80 L 300 80 L 70 350 Z M 450 460 L 670 240 M 670 460 L 450 240"; adv = 900; break;
    case 0x21A9: spec = "s M 760 640 L 760 330 L 130 330 M 310 500 L 130 330 L 310 160"; adv = 860; break;
    case 0x2190: spec = "s M 820 340 L 90 340 M 340 590 L 90 340 L 340 90"; adv = 900; break;
    case 0x2192: spec = "s M 80 340 L 810 340 M 560 590 L 810 340 L 560 90"; adv = 900; break;
    case 0x2191: spec = "s M 440 700 L 440 30 M 190 450 L 440 700 L 690 450"; break;
    case 0x2193: spec = "s M 440 700 L 440 30 M 190 280 L 440 30 L 690 280"; break;
    case 0x2713: spec = "s M 110 360 L 340 120 L 780 620"; break;
    case 0x2715: spec = "s M 150 620 L 690 80 M 690 620 L 150 80"; adv = 840; break;
    case 0x25B2: spec = "f M 440 660 L 800 80 L 80 80 Z"; break;
    case 0x25BC: spec = "f M 440 40 L 800 620 L 80 620 Z"; break;
    case 0x25CF: spec = "f O 420 350 300"; adv = 840; break;
    case 0x25CB: spec = "s O 420 350 280"; adv = 840; break;
    case 0x25A0: spec = "f M 120 660 L 720 660 L 720 60 L 120 60 Z"; adv = 840; break;
    case 0x25A1: spec = "s M 120 660 L 720 660 L 720 60 L 120 60 Z"; adv = 840; break;
    case 0x20BA: spec = "s M 300 720 L 300 20 C 620 20 740 170 760 320 M 130 400 L 580 600 M 130 240 L 580 440"; adv = 820; break;
    default: return -1;
    }
    CGContextSaveGState(cx);
    CGContextTranslateCTM(cx, x, y);
    CGContextScaleCTM(cx, size / 1000, size / 1000);
    CGContextSetLineCap(cx, kCGLineCapRound);
    CGContextSetLineJoin(cx, kCGLineJoinRound);
    CGContextSetLineWidth(cx, bold ? 110 : 82);
    if (c == 0x2318) { // ⌘: kare ve dort kosede disa halka
        double X = 440, Y = 350, a = 115, r = 105;
        double seg[4][4] = {{X - a, Y - a - r, X - a, Y + a + r}, {X + a, Y - a - r, X + a, Y + a + r},
                            {X - a - r, Y - a, X + a + r, Y - a}, {X - a - r, Y + a, X + a + r, Y + a}};
        for (int i = 0; i < 4; i++) {
            CGContextMoveToPoint(cx, seg[i][0], seg[i][1]);
            CGContextAddLineToPoint(cx, seg[i][2], seg[i][3]);
        }
        struct { double x, y, a0, a1; int cw; } arc[4] = {
            {X + a + r, Y + a + r, M_PI, -M_PI / 2, 1}, {X - a - r, Y + a + r, 0, 3 * M_PI / 2, 0},
            {X + a + r, Y - a - r, M_PI, M_PI / 2, 0}, {X - a - r, Y - a - r, 0, M_PI / 2, 1}};
        for (int i = 0; i < 4; i++) {
            CGContextMoveToPoint(cx, arc[i].x + r * cos(arc[i].a0), arc[i].y + r * sin(arc[i].a0));
            CGContextAddArc(cx, arc[i].x, arc[i].y, r, arc[i].a0, arc[i].a1, arc[i].cw);
        }
        CGContextStrokePath(cx);
    } else sym_draw(cx, spec);
    CGContextRestoreGState(cx);
    return adv * size / 1000;
}
static NSFont *need_font(NSString *name, double size) {
    NSFont *f = [NSFont fontWithName:name size:size];
    if (!f) { fprintf(stderr, "yazi tipi yok: %s\n", name.UTF8String); exit(1); }
    return f;
}
static void open_font(NSString *id_, int size, NSString *weight, int mono, int bold, NSString *chars) {
    o_nominal = size;
    o_mono = mono;
    o_bold = bold;
    // Mukta ayni punto degerinde daha kucuk gorunur; genislikler esitlenir
    font(id_, mono ? need_font(@"PTMono-Regular", size) : need_font([@"MuktaMahee-" stringByAppendingString:weight], size * 1.12), chars);
}
static void open_fonts(NSString *set) {
    static const struct { __unsafe_unretained NSString *id_, *w; int size, mono, bold; } f[] = {
        {@"r11", @"Regular", 11, 0, 0}, {@"m11", @"SemiBold", 11, 0, 1}, {@"r13", @"Regular", 13, 0, 0},
        {@"m13", @"Medium", 13, 0, 0}, {@"s13", @"Bold", 13, 0, 1}, {@"r14", @"Regular", 14, 0, 0},
        {@"s14", @"Bold", 14, 0, 1}, {@"s15", @"SemiBold", 15, 0, 1}, {@"s17", @"SemiBold", 17, 0, 1},
        {@"r20", @"Regular", 20, 0, 0}, {@"b22", @"Bold", 22, 0, 1}, {@"b28", @"Bold", 28, 0, 1},
        {@"mono", @"Regular", 13, 1, 0}};
    for (unsigned i = 0; i < sizeof f / sizeof f[0]; i++) open_font(f[i].id_, f[i].size, f[i].w, f[i].mono, f[i].bold, set);
    open_font(@"l44", 44, @"Light", 0, 0, @"0123456789.,:-−+×÷=%()∞ ıöüABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
    open_font(@"clk", 116, @"SemiBold", 0, 1, @"0123456789: ");
}
// lisans dosyasi: telif satirlari yazi tiplerinin kendisinden okunur
static void open_license(NSString *path) {
    NSMutableString *s = [NSMutableString stringWithString:
        @"TALA-OS yazi tipleri\n====================\n\n"
        @"Ekrandaki yazilar asagidaki yazi tiplerinden bit esleme olarak uretilmistir (degistirilmis surum).\n"
        @"Ozel yazi tipi adlari kullanilmaz. Mukta Mahee: SIL Open Font License 1.1 (metni OFL.txt'de);\n"
        @"PT Mono: ParaType Free Font License (asagida).\n\n"];
    for (NSString *n in @[@"MuktaMahee-Regular", @"PTMono-Regular"]) {
        CTFontRef f = (__bridge CTFontRef)need_font(n, 12);
        CFStringRef keys[] = {kCTFontFamilyNameKey, kCTFontCopyrightNameKey, kCTFontManufacturerNameKey, kCTFontLicenseNameKey, kCTFontLicenseURLNameKey};
        const char *labels[] = {"Ad", "Telif", "Yapimci", "Lisans", "Lisans adresi"};
        for (int i = 0; i < 5; i++) {
            NSString *v = CFBridgingRelease(CTFontCopyName(f, keys[i]));
            if (v.length) [s appendFormat:@"%s: %@\n", labels[i], [v stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]];
        }
        [s appendString:@"\n"];
    }
    [s writeToFile:path atomically:YES encoding:NSUTF8StringEncoding error:NULL];
}
