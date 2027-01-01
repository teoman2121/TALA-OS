// mkassets.m icindeki disk ikonu (ayni cizim)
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
