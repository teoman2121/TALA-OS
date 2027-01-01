// Gorsel paketi uretir: <dizin>/ASSETS.BIN (ve Mac surumunde <dizin>/WALLn.BIN)
// Iki bicim:
//   -DTALA_OPEN  yayinlanan surum: butun gorseller ozgun (openart.h), yazi tipleri acik lisansli
//   (yoksa)      kisisel surum: ikon, simge, yazi tipi ve duvar kagitlari BU Mac'ten alinir;
//                Apple'a ait olduklari icin boyle bir disk paylasilamaz
// Kullanim: mkassets <dizin> [hesap-adresi.txt]
#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <CoreImage/CoreImage.h>
#include <stdio.h>

enum { T_IMAGE = 1, T_MASK = 2, T_FONT = 3, T_CURSOR = 4, T_TEXT = 5 };
typedef struct { char name[24]; uint32_t type, w, h, extra, off, size; } Entry;

static Entry entries[1024];
static int nentries;
static NSMutableData *blob;

static void add(NSString *name, int type, int w, int h, uint32_t extra, const void *data, size_t size) {
    Entry *e = &entries[nentries++];
    strncpy(e->name, name.UTF8String, 23);
    e->type = type; e->w = w; e->h = h; e->extra = extra;
    e->off = (uint32_t)blob.length; e->size = (uint32_t)size;
    [blob appendBytes:data length:size];
    while (blob.length % 8) { uint8_t z = 0; [blob appendBytes:&z length:1]; }
}

static CGContextRef bgra_context(void *buf, int w, int h) {
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef cx = CGBitmapContextCreate(buf, w, h, 8, w * 4, cs,
        (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(cs);
    return cx;
}

static uint32_t *render_image(NSImage *img, int w, int h) {
    uint32_t *buf = calloc((size_t)w * h, 4);
    CGContextRef cx = bgra_context(buf, w, h);
    NSGraphicsContext *g = [NSGraphicsContext graphicsContextWithCGContext:cx flipped:NO];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:g];
    g.imageInterpolation = NSImageInterpolationHigh;
    [img drawInRect:NSMakeRect(0, 0, w, h) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
    [NSGraphicsContext restoreGraphicsState];
    CGContextRelease(cx);
    return buf;
}

static void add_icon(NSString *id_, NSImage *img) {
    if (!img) { fprintf(stderr, "ikon yok: %s\n", id_.UTF8String); return; }
    int sizes[] = {128, 64, 32, 18};
    for (int i = 0; i < 4; i++) {
        int s = sizes[i];
        uint32_t *px = render_image(img, s, s);
        add([NSString stringWithFormat:@"i.%@.%d", id_, s], T_IMAGE, s, s, 0, px, (size_t)s * s * 4);
        free(px);
    }
}

// TALA diski: kendi cizimimiz (gumus govde, TALA isareti)
static NSImage *disk_icon(void) {
    return [NSImage imageWithSize:NSMakeSize(128, 128) flipped:NO drawingHandler:^BOOL(NSRect r) {
        CGContextRef cx = NSGraphicsContext.currentContext.CGContext;
        CGContextScaleCTM(cx, r.size.width / 128.0, r.size.height / 128.0);
        NSBezierPath *body = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(20, 10, 88, 108) xRadius:13 yRadius:13];
        CGContextSetShadowWithColor(cx, CGSizeMake(0, -3), 6, [NSColor colorWithWhite:0 alpha:0.35].CGColor);
        [[NSColor colorWithWhite:0.78 alpha:1] setFill];
        [body fill];
        CGContextSetShadowWithColor(cx, CGSizeZero, 0, NULL);
        NSGradient *g = [[NSGradient alloc] initWithStartingColor:[NSColor colorWithWhite:0.93 alpha:1]
                                                     endingColor:[NSColor colorWithWhite:0.74 alpha:1]];
        [g drawInBezierPath:body angle:-90];
        NSBezierPath *lip = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(20, 10, 88, 26) xRadius:11 yRadius:11];
        [[NSColor colorWithWhite:0.64 alpha:1] setFill];
        [lip fill];
        [[NSColor colorWithWhite:0.99 alpha:0.8] setFill];
        NSRectFill(NSMakeRect(24, 35, 80, 1.5));
        [[NSColor colorWithSRGBRed:0.25 green:0.85 blue:0.35 alpha:1] setFill];
        [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(32, 20, 6, 6)] fill];
        [[NSColor colorWithWhite:0.52 alpha:1] setStroke];
        NSBezierPath *mark = [NSBezierPath bezierPath];
        mark.lineWidth = 7;
        mark.lineCapStyle = NSLineCapStyleRound;
        [mark moveToPoint:NSMakePoint(44, 80)];
        [mark curveToPoint:NSMakePoint(84, 80) controlPoint1:NSMakePoint(51, 97) controlPoint2:NSMakePoint(77, 97)];
        [mark moveToPoint:NSMakePoint(64, 80)];
        [mark lineToPoint:NSMakePoint(64, 56)];
        [mark stroke];
        return YES;
    }];
}

static void app_icon(NSString *id_, NSString *path) {
    if (![[NSFileManager defaultManager] fileExistsAtPath:path]) { fprintf(stderr, "yok: %s\n", path.UTF8String); return; }
    add_icon(id_, [[NSWorkspace sharedWorkspace] iconForFile:path]);
}

static void symbol(NSString *alias, NSString *name, int pt) {
    NSImage *s = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if (!s) { fprintf(stderr, "simge yok: %s\n", name.UTF8String); return; }
    s = [s imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithPointSize:pt weight:NSFontWeightMedium]];
    int w = (int)ceil(s.size.width), h = (int)ceil(s.size.height);
    uint32_t *px = render_image(s, w, h);
    uint8_t *a = malloc((size_t)w * h);
    for (int i = 0; i < w * h; i++) a[i] = px[i] >> 24;
    add([NSString stringWithFormat:@"s.%@.%d", alias, pt], T_MASK, w, h, 0, a, (size_t)w * h);
    free(px); free(a);
}

static void font(NSString *id_, NSFont *nsf, NSString *chars);
#ifdef TALA_OPEN
#include "openart.h"
#endif

typedef struct { uint16_t px, ascent, descent, lineh, n, pad; } FontHdr;
typedef struct { uint16_t cp, adv; int16_t xoff, yoff; uint16_t w, h; uint32_t off; } GlyphRec;

static void font(NSString *id_, NSFont *nsf, NSString *chars) {
    CTFontRef f = (__bridge CTFontRef)nsf;
    int size = (int)lround(nsf.pointSize);
    NSUInteger n = chars.length;
    GlyphRec *recs = calloc(n, sizeof *recs);
    NSMutableData *pix = [NSMutableData data];
    int asc = (int)lround(CTFontGetAscent(f)), desc = (int)lround(CTFontGetDescent(f));
    FontHdr hd = {(uint16_t)size, (uint16_t)asc, (uint16_t)desc, (uint16_t)(asc + desc + lround(CTFontGetLeading(f))), (uint16_t)n, 0};
#ifdef TALA_OPEN
    int lh;
    open_metrics(&asc, &desc, &lh);
    hd = (FontHdr){(uint16_t)o_nominal, (uint16_t)asc, (uint16_t)desc, (uint16_t)lh, (uint16_t)n, 0};
#endif
    int W = size * 3 + 16, H = size * 3 + 16, pad = size / 2 + 6, base = size + 4;
    uint8_t *bm = malloc((size_t)W * H);
    for (NSUInteger i = 0; i < n; i++) {
        unichar c = [chars characterAtIndex:i];
        memset(bm, 0, (size_t)W * H);
        CGContextRef cx = CGBitmapContextCreate(bm, W, H, 8, W, NULL, (CGBitmapInfo)kCGImageAlphaOnly);
        CGContextSetShouldAntialias(cx, true);
        CGContextSetShouldSmoothFonts(cx, false);
        CGContextSetShouldSubpixelPositionFonts(cx, false);
        double adv = -1;
#ifdef TALA_OPEN
        CGGlyph gl = 0;
        if (!CTFontGetGlyphsForCharacters(f, &c, &gl, 1)) { // acik yazi tipinde yok: kendi cizimimiz
            adv = open_glyph(cx, c, o_nominal, pad, base, o_bold);
            if (adv < 0) { fprintf(stderr, "eksik karakter U+%04X (%s)\n", c, id_.UTF8String); exit(1); }
        }
#endif
        if (adv < 0) {
            NSDictionary *attr = @{(id)kCTFontAttributeName: nsf, (id)kCTForegroundColorFromContextAttributeName: @YES};
            NSAttributedString *as = [[NSAttributedString alloc] initWithString:[NSString stringWithCharacters:&c length:1] attributes:attr];
            CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)as);
            adv = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
            CGContextSetTextPosition(cx, pad, base);
            CTLineDraw(line, cx);
            CFRelease(line);
        }
        CGContextRelease(cx);
        int x0 = W, y0 = H, x1 = 0, y1 = 0;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
                if (bm[y * W + x]) {
                    if (x < x0) x0 = x;
                    if (x >= x1) x1 = x + 1;
                    if (y < y0) y0 = y;
                    if (y >= y1) y1 = y + 1;
                }
        recs[i].cp = c;
        recs[i].adv = (uint16_t)lround(adv * 64);
        recs[i].off = (uint32_t)pix.length;
        if (x1 > x0) {
            recs[i].xoff = (int16_t)(x0 - pad);
            recs[i].yoff = (int16_t)(y0 - (H - base - asc)); // satir ust kenarina gore
            recs[i].w = (uint16_t)(x1 - x0);
            recs[i].h = (uint16_t)(y1 - y0);
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++) {
                    uint8_t v = (uint8_t)lround(pow(bm[y * W + x] / 255.0, 0.88) * 255.0);
                    [pix appendBytes:&v length:1];
                }
        }
    }
    free(bm);
    NSMutableData *out = [NSMutableData data];
    [out appendBytes:&hd length:sizeof hd];
    [out appendBytes:recs length:n * sizeof *recs];
    [out appendData:pix];
    add([NSString stringWithFormat:@"f.%@", id_], T_FONT, size, hd.lineh, 0, out.bytes, out.length);
    free(recs);
}

static void logo(int s) {
    uint8_t *a = calloc((size_t)s * s, 1);
    CGContextRef cx = CGBitmapContextCreate(a, s, s, 8, s, NULL, (CGBitmapInfo)kCGImageAlphaOnly);
    CGContextScaleCTM(cx, s / 100.0, s / 100.0);
    CGContextSetLineCap(cx, kCGLineCapRound);
    CGContextSetLineWidth(cx, 15);
    // TALA isareti: yay biciminde ust cizgi ve govde
    CGContextMoveToPoint(cx, 13, 60);
    CGContextAddCurveToPoint(cx, 28, 94, 72, 94, 87, 60);
    CGContextStrokePath(cx);
    CGContextMoveToPoint(cx, 50, 58);
    CGContextAddLineToPoint(cx, 50, 13);
    CGContextStrokePath(cx);
    add([NSString stringWithFormat:@"logo.%d", s], T_MASK, s, s, 0, a, (size_t)s * s);
    CGContextRelease(cx);
    free(a);
}

// hesap sayfasinin karekodu: 1 = koyu modul (yalnizca kod; adres "url" kaydinda)
static void qr_asset(NSString *url) {
    CIFilter *f = [CIFilter filterWithName:@"CIQRCodeGenerator"];
    [f setValue:[url dataUsingEncoding:NSISOLatin1StringEncoding] forKey:@"inputMessage"];
    [f setValue:@"M" forKey:@"inputCorrectionLevel"];
    CGImageRef img = [[CIContext context] createCGImage:f.outputImage fromRect:f.outputImage.extent];
    int n = (int)CGImageGetWidth(img);
    uint32_t *px = calloc((size_t)n * n, 4);
    CGContextRef cx = bgra_context(px, n, n);
    CGContextSetInterpolationQuality(cx, kCGInterpolationNone);
    CGContextDrawImage(cx, CGRectMake(0, 0, n, n), img);
    CGContextRelease(cx);
    CGImageRelease(img);
    uint8_t *m = malloc((size_t)n * n);
    for (int i = 0; i < n * n; i++) m[i] = (px[i] & 0xFF) < 128 ? 255 : 0;
    add(@"qr", T_MASK, n, n, 0, m, (size_t)n * n);
    const char *u = url.UTF8String;
    add(@"url", T_TEXT, 0, 0, 0, u, strlen(u) + 1);
    free(px);
    free(m);
}

static void cursor(NSString *id_, NSCursor *c, double k) {
    NSImage *img = c.image;
    int w = (int)ceil(img.size.width * k), h = (int)ceil(img.size.height * k);
    uint32_t *px = render_image(img, w, h);
    uint32_t hot = (uint32_t)lround(c.hotSpot.x * k) | (uint32_t)lround(c.hotSpot.y * k) << 16;
    add([NSString stringWithFormat:@"cur.%@", id_], T_CURSOR, w, h, hot, px, (size_t)w * h * 4);
    free(px);
}

static void chess_pieces(void) {
    // sira: beyaz K Q R B N P, siyah k q r b n p
    CTFontRef f = CTFontCreateWithName(CFSTR("Apple Symbols"), 62, NULL);
    for (int i = 0; i < 12; i++) {
        int white = i < 6, k = i % 6, s = 72;
        unichar fill = (unichar)(0x265A + k), line = (unichar)(0x2654 + k);
        uint32_t *px = calloc((size_t)s * s, 4);
        CGContextRef cx = bgra_context(px, s, s);
        CGContextSetShadowWithColor(cx, CGSizeMake(0, -2), 3, CGColorGetConstantColor(kCGColorBlack));
        unichar layers[2] = {fill, white ? line : fill};
        double cols[2] = {white ? 1.0 : 0.13, white ? 0.16 : 0.13};
        for (int l = 0; l < (white ? 2 : 1); l++) {
            CGColorRef col = CGColorCreateGenericGray(cols[l], 1);
            NSDictionary *attr = @{(id)kCTFontAttributeName: (__bridge id)f, (id)kCTForegroundColorAttributeName: (__bridge id)col};
            NSAttributedString *as = [[NSAttributedString alloc] initWithString:[NSString stringWithCharacters:&layers[l] length:1] attributes:attr];
            CTLineRef ln = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)as);
            double w = CTLineGetTypographicBounds(ln, NULL, NULL, NULL);
            CGContextSetTextPosition(cx, (s - w) / 2, 14);
            CTLineDraw(ln, cx);
            CFRelease(ln);
            CGColorRelease(col);
            CGContextSetShadowWithColor(cx, CGSizeZero, 0, NULL);
        }
        CGContextRelease(cx);
        add([NSString stringWithFormat:@"chess.%d", i], T_IMAGE, s, s, 0, px, (size_t)s * s * 4);
        free(px);
    }
    CFRelease(f);
}

// duvar kagidi: 16:9 kirp, 1920x1080 BGRX yaz, kucuk resim ve ad ekle
static int wallpaper(NSString *path, int index, NSString *title, int slot, NSString *dir) {
    CGImageSourceRef src = CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path], NULL);
    if (!src) return 0;
    if ((int)CGImageSourceGetCount(src) <= index) { CFRelease(src); return 0; }
    CGImageRef img = CGImageSourceCreateImageAtIndex(src, index, NULL);
    CFRelease(src);
    if (!img) return 0;
    double iw = CGImageGetWidth(img), ih = CGImageGetHeight(img);
    int W = 1920, H = 1080;
    double k = fmax(W / iw, H / ih);
    CGRect r = CGRectMake((W - iw * k) / 2, (H - ih * k) / 2, iw * k, ih * k);
    uint32_t *px = calloc((size_t)W * H, 4);
    CGContextRef cx = bgra_context(px, W, H);
    CGContextSetInterpolationQuality(cx, kCGInterpolationHigh);
    CGContextDrawImage(cx, r, img);
    CGImageRef full = CGBitmapContextCreateImage(cx);
    CGContextRelease(cx);
    for (int i = 0; i < W * H; i++) px[i] |= 0xFF000000u;
    NSData *d = [NSData dataWithBytesNoCopy:px length:(size_t)W * H * 4 freeWhenDone:NO];
    [d writeToFile:[dir stringByAppendingPathComponent:[NSString stringWithFormat:@"WALL%d.BIN", slot]] atomically:YES];
    int tw = 200, th = 112;
    uint32_t *tp = calloc((size_t)tw * th, 4);
    CGContextRef tc = bgra_context(tp, tw, th);
    CGContextSetInterpolationQuality(tc, kCGInterpolationHigh);
    CGContextDrawImage(tc, CGRectMake(0, 0, tw, th), full);
    CGContextRelease(tc);
    add([NSString stringWithFormat:@"wp.%d", slot], T_IMAGE, tw, th, 0, tp, (size_t)tw * th * 4);
    const char *t = title.UTF8String;
    add([NSString stringWithFormat:@"wn.%d", slot], T_TEXT, 0, 0, 0, t, strlen(t) + 1);
    CGImageRelease(img); CGImageRelease(full);
    free(tp); free(px);
    return 1;
}

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc < 2) return 1;
        NSString *out = @(argv[1]);
        [NSApplication sharedApplication];
        blob = [NSMutableData data];
        int slot = 0;

#ifdef TALA_OPEN
        open_icons();
        add_icon(@"disk", disk_icon()); // zaten kendi cizimimiz
        open_license([out stringByAppendingPathComponent:@"FONTS.txt"]);
#else
        NSWorkspace *ws = [NSWorkspace sharedWorkspace];
        app_icon(@"finder", @"/System/Library/CoreServices/Finder.app");
        app_icon(@"apps", @"/System/Applications/Apps.app");
        app_icon(@"notes", @"/System/Applications/Notes.app");
        app_icon(@"calc", @"/System/Applications/Calculator.app");
        app_icon(@"reminders", @"/System/Applications/Reminders.app");
        app_icon(@"clock", @"/System/Applications/Clock.app");
        app_icon(@"photos", @"/System/Applications/Photos.app");
        app_icon(@"preview", @"/System/Applications/Preview.app");
        app_icon(@"textedit", @"/System/Applications/TextEdit.app");
        app_icon(@"freeform", @"/System/Applications/Freeform.app");
        app_icon(@"chess", @"/System/Applications/Chess.app");
        app_icon(@"stickies", @"/System/Applications/Stickies.app");
        app_icon(@"activity", @"/System/Applications/Utilities/Activity Monitor.app");
        app_icon(@"terminal", @"/System/Applications/Utilities/Terminal.app");
        app_icon(@"settings", @"/System/Applications/System Settings.app");
        app_icon(@"browser", @"/Applications/Safari.app");
        app_icon(@"store", @"/System/Applications/App Store.app");
        add_icon(@"appimage", [ws iconForContentType:UTTypeApplicationBundle]);
        add_icon(@"winexe", [ws iconForContentType:UTTypeEXE]);

        add_icon(@"folder", [ws iconForContentType:UTTypeFolder]);
        add_icon(@"doc", [ws iconForContentType:UTTypePlainText]);
        add_icon(@"imgdoc", [ws iconForContentType:UTTypeBMP]);
        add_icon(@"exec", [ws iconForContentType:UTTypeUnixExecutable]);
        add_icon(@"disk", disk_icon());
        add_icon(@"trash", [NSImage imageNamed:NSImageNameTrashEmpty]);
        add_icon(@"trashfull", [NSImage imageNamed:NSImageNameTrashFull]);
        add_icon(@"computer", [NSImage imageNamed:NSImageNameComputer]);
        add_icon(@"user", [NSImage imageNamed:NSImageNameUser]);
        add_icon(@"caution", [NSImage imageNamed:NSImageNameCaution]);
#endif

        NSString *syms[][2] = {
            {@"search", @"magnifyingglass"}, {@"cc", @"switch.2"}, {@"left", @"chevron.left"}, {@"right", @"chevron.right"},
            {@"down", @"chevron.down"}, {@"up", @"chevron.up"}, {@"grid", @"square.grid.2x2"}, {@"list", @"list.bullet"},
            {@"folder", @"folder"}, {@"doc", @"doc"}, {@"doctext", @"doc.text"}, {@"trash", @"trash"}, {@"desktop", @"menubar.dock.rectangle"},
            {@"drive", @"internaldrive"}, {@"download", @"arrow.down.circle"}, {@"clock", @"clock"}, {@"gear", @"gearshape.fill"},
            {@"brush", @"paintbrush.fill"}, {@"photo", @"photo"}, {@"wall", @"photo.on.rectangle"}, {@"display", @"sun.max.fill"},
            {@"keyboard", @"keyboard.fill"}, {@"globe", @"globe"}, {@"person", @"person.fill"}, {@"lock", @"lock.fill"},
            {@"moon", @"moon.fill"}, {@"sunmin", @"sun.min.fill"}, {@"plus", @"plus"}, {@"compose", @"square.and.pencil"},
            {@"xmark", @"xmark"}, {@"minus", @"minus"}, {@"zoom", @"arrow.up.left.and.arrow.down.right"}, {@"check", @"checkmark"},
            {@"checkfill", @"checkmark.circle.fill"}, {@"circle", @"circle"}, {@"bell", @"bell.fill"}, {@"info", @"info.circle.fill"},
            {@"access", @"accessibility"}, {@"dock", @"dock.rectangle"}, {@"calendar", @"calendar"}, {@"sidebar", @"sidebar.left"},
            {@"power", @"power"}, {@"restart", @"arrow.clockwise"}, {@"sleep", @"bed.double.fill"}, {@"eraser", @"eraser.fill"},
            {@"pencil", @"pencil"}, {@"save", @"square.and.arrow.down"}, {@"share", @"square.and.arrow.up"}, {@"more", @"ellipsis.circle"},
            {@"play", @"play.fill"}, {@"pause", @"pause.fill"}, {@"stop", @"stop.fill"}, {@"wifi", @"wifi"},
            {@"apps", @"square.grid.3x3.fill"}, {@"clipboard", @"doc.on.clipboard"}, {@"scissors", @"scissors"}, {@"copy", @"doc.on.doc"},
            {@"warning", @"exclamationmark.triangle.fill"}, {@"home", @"house"}, {@"cpu", @"cpu"}, {@"memory", @"memorychip"},
            {@"timer", @"timer"}, {@"stopwatch", @"stopwatch"}, {@"note", @"note.text"}, {@"apprect", @"macwindow"},
            {@"mission", @"rectangle.3.group"}, {@"camera", @"camera.fill"}, {@"pointer", @"cursorarrow"}, {@"textsize", @"textformat.size"},
            {@"undo", @"arrow.uturn.backward"}, {@"eye", @"eye"}, {@"star", @"star.fill"}, {@"logout", @"rectangle.portrait.and.arrow.right"},
            {@"antenna", @"antenna.radiowaves.left.and.right"}, {@"net", @"network"}, {@"battery", @"battery.100"},
            {@"wave", @"waveform"}, {@"sparkles", @"sparkles"}, {@"speaker", @"speaker.wave.2.fill"}, {@"hourglass", @"hourglass"},
            {@"hand", @"hand.raised.fill"}, {@"key", @"key.fill"}, {@"users", @"person.2.fill"}, {@"at", @"at"},
            {@"game", @"gamecontroller.fill"}, {@"card", @"creditcard.fill"}, {@"mouse", @"computermouse.fill"},
            {@"tap", @"rectangle.and.hand.point.up.left.fill"}, {@"printer", @"printer.fill"},
            {@"sync", @"arrow.triangle.2.circlepath"}, {@"airdrop", @"dot.radiowaves.left.and.right"},
            {@"listr", @"list.bullet.rectangle"}, {@"calclock", @"calendar.badge.clock"},
            {@"backup", @"clock.arrow.circlepath"}, {@"reset", @"arrow.counterclockwise"}, {@"extdrive", @"externaldrive.fill"},
            {@"shield", @"lock.shield.fill"}, {@"updown", @"chevron.up.chevron.down"},
        };
        for (unsigned i = 0; i < sizeof syms / sizeof syms[0]; i++) {
#ifdef TALA_OPEN
            open_symbol(syms[i][0], 13);
            open_symbol(syms[i][0], 18);
            open_symbol(syms[i][0], 28);
#else
            symbol(syms[i][0], syms[i][1], 13);
            symbol(syms[i][0], syms[i][1], 18);
            symbol(syms[i][0], syms[i][1], 28);
#endif
        }

        NSMutableString *set = [NSMutableString string];
        for (unichar c = 32; c < 127; c++) [set appendFormat:@"%C", c];
        [set appendString:@"ÇĞİÖŞÜçğıöşüÂÎÛâîûéÉ°±²³·×÷µ«»•…–—‘’“”‹›€₺©®™←→↑↓✓✕⌘⌥⇧⌃⌫↩−№▲▼●○■□"
                          @"ÀÁÃÄÅÆÈÊËÌÍÏÐÑÒÓÔÕØÙÚÝàáãäåæèêëìíïðñòóôõøùúýÿßŒœ¿¡ĄąĆćĘęŁłŃńŚśŹźŻż"];
#ifdef TALA_OPEN
        open_fonts(set);
#else
        struct { NSString *id_; double size; CGFloat w; int mono; } fonts[] = {
            {@"r11", 11, NSFontWeightRegular, 0}, {@"m11", 11, NSFontWeightSemibold, 0},
            {@"r13", 13, NSFontWeightRegular, 0}, {@"m13", 13, NSFontWeightMedium, 0}, {@"s13", 13, NSFontWeightBold, 0},
            {@"r14", 14, NSFontWeightRegular, 0}, {@"s14", 14, NSFontWeightBold, 0},
            {@"s15", 15, NSFontWeightSemibold, 0}, {@"s17", 17, NSFontWeightSemibold, 0}, {@"r20", 20, NSFontWeightRegular, 0},
            {@"b22", 22, NSFontWeightBold, 0}, {@"b28", 28, NSFontWeightBold, 0}, {@"mono", 13, NSFontWeightRegular, 1},
        };
        for (unsigned i = 0; i < sizeof fonts / sizeof fonts[0]; i++) {
            NSFont *f = fonts[i].mono ? [NSFont monospacedSystemFontOfSize:fonts[i].size weight:fonts[i].w]
                                      : [NSFont systemFontOfSize:fonts[i].size weight:fonts[i].w];
            font(fonts[i].id_, f, set);
        }
        font(@"l44", [NSFont systemFontOfSize:44 weight:NSFontWeightLight], @"0123456789.,:-−+×÷=%()∞ ıöüABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
        font(@"clk", [NSFont monospacedDigitSystemFontOfSize:116 weight:NSFontWeightSemibold], @"0123456789: ");
#endif

        logo(16); logo(34); logo(96); logo(160);
        if (argc > 2) {
            NSString *u = [NSString stringWithContentsOfFile:@(argv[2]) encoding:NSUTF8StringEncoding error:NULL];
            u = [u stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
            if (u.length) qr_asset(u);
        }
#ifdef TALA_OPEN
        open_cursors();
        open_chess();
#else
        cursor(@"arrow", [NSCursor arrowCursor], 1.2);
        cursor(@"ibeam", [NSCursor IBeamCursor], 1.2);
        cursor(@"hand", [NSCursor pointingHandCursor], 1.2);
        chess_pieces();

        NSString *home = NSHomeDirectory();
        struct { NSString *path; int idx; NSString *title; } walls[] = {
            {@"/System/Library/Desktop Pictures/Sonoma.heic", 0, @"Sonoma"},
            {@"/System/Library/Desktop Pictures/Sonoma.heic", 1, @"Sonoma Koyu"},
            {@"/System/Library/Desktop Pictures/.wallpapers/Sonoma Horizon/Sonoma Horizon.heic", 0, @"Sonoma Ufuk"},
            {@"/System/Library/Desktop Pictures/Radial Sky Blue.heic", 0, @"Radyal Gök Mavisi"},
            {@"/System/Library/Desktop Pictures/Mac Blue.heic", 0, @"Mac Mavi"},
            {@"/System/Library/Desktop Pictures/Mac Purple.heic", 0, @"Mac Mor"},
            {[home stringByAppendingPathComponent:@"Library/Application Support/com.apple.mobileAssetDesktop/Pro Black.heic"], 0, @"Pro Siyah"},
            {@"/System/Library/Desktop Pictures/iMac Blue.heic", 0, @"iMac Mavi"},
        };
        for (unsigned i = 0; i < sizeof walls / sizeof walls[0] && slot < 7; i++)
            slot += wallpaper(walls[i].path, walls[i].idx, walls[i].title, slot, out);
        if (!slot) fprintf(stderr, "uyari: duvar kagidi bulunamadi, uretilen desenler kullanilacak\n");
#endif

        NSMutableData *file = [NSMutableData data];
        uint32_t head[2] = {0x314B5054u /* TPK1 */, (uint32_t)nentries};
        [file appendBytes:head length:8];
        uint32_t base = 8 + nentries * sizeof(Entry);
        for (int i = 0; i < nentries; i++) entries[i].off += base;
        [file appendBytes:entries length:nentries * sizeof(Entry)];
        [file appendData:blob];
        [file writeToFile:[out stringByAppendingPathComponent:@"ASSETS.BIN"] atomically:YES];
        printf("varliklar: %d kayit, %lu KB, %d duvar kagidi\n", nentries, (unsigned long)file.length / 1024, slot);
    }
    return 0;
}
