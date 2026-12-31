/* Satranc: tam hamle kurallari + alfa-beta rakip */
enum { PK, PQ, PR, PB, PN, PP };
typedef struct { u8 from, to, piece, cap, flags, castle; i8 ep; } Move;
enum { MF_CASTLE = 1, MF_EP = 2, MF_PROMO = 4 };
typedef struct {
    u8 b[64];
    int turn, castle, ep;
    Move hist[600];
    int nhist;
    int sel, think, over;
    CH status[64];
    u8 targets[64];
    int shown_thinking;
} Chess;

#define PCOL(p) (((p) - 1) / 6)
#define PTYPE(p) (((p) - 1) % 6)
#define PIECE(c, t) ((c) * 6 + (t) + 1)

static void chess_reset(Chess *c) {
    static const int back_[] = {PR, PN, PB, PQ, PK, PB, PN, PR};
    memset(c->b, 0, 64);
    for (int i = 0; i < 8; i++) {
        c->b[i] = PIECE(1, back_[i]);
        c->b[8 + i] = PIECE(1, PP);
        c->b[48 + i] = PIECE(0, PP);
        c->b[56 + i] = PIECE(0, back_[i]);
    }
    c->turn = 0;
    c->castle = 15;
    c->ep = -1;
    c->nhist = 0;
    c->sel = -1;
    c->think = 0;
    c->over = 0;
    scpy(c->status, u"Sıra sizde (beyaz)", 64);
}

static const int KN[8][2] = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
static const int KD[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

static int attacked(const Chess *c, int sq, int by) {
    int x = sq % 8, y = sq / 8;
    int pdir = by == 0 ? 1 : -1; /* beyaz piyon asagidan vurur */
    for (int dx = -1; dx <= 1; dx += 2) {
        int px = x + dx, py = y + pdir;
        if (px >= 0 && px < 8 && py >= 0 && py < 8 && c->b[py * 8 + px] == PIECE(by, PP)) return 1;
    }
    for (int i = 0; i < 8; i++) {
        int px = x + KN[i][0], py = y + KN[i][1];
        if (px >= 0 && px < 8 && py >= 0 && py < 8 && c->b[py * 8 + px] == PIECE(by, PN)) return 1;
        px = x + KD[i][0];
        py = y + KD[i][1];
        if (px >= 0 && px < 8 && py >= 0 && py < 8 && c->b[py * 8 + px] == PIECE(by, PK)) return 1;
        for (int d = 1; d < 8; d++) {
            px = x + KD[i][0] * d;
            py = y + KD[i][1] * d;
            if (px < 0 || px >= 8 || py < 0 || py >= 8) break;
            int p = c->b[py * 8 + px];
            if (!p) continue;
            if (PCOL(p) == by && (PTYPE(p) == PQ || PTYPE(p) == (i < 4 ? PR : PB))) return 1;
            break;
        }
    }
    return 0;
}
static int king_sq(const Chess *c, int col) {
    for (int i = 0; i < 64; i++)
        if (c->b[i] == PIECE(col, PK)) return i;
    return 0;
}
static void add_move(const Chess *c, Move *m, int *n, int from, int to, int flags) {
    Move *v = &m[(*n)++];
    v->from = from;
    v->to = to;
    v->piece = c->b[from];
    v->cap = flags & MF_EP ? PIECE(!c->turn, PP) : c->b[to];
    v->flags = flags;
}
static int gen_pseudo(const Chess *c, Move *m) {
    int n = 0, col = c->turn;
    for (int s = 0; s < 64; s++) {
        int p = c->b[s];
        if (!p || PCOL(p) != col) continue;
        int x = s % 8, y = s / 8, t = PTYPE(p);
        if (t == PP) {
            int dir = col == 0 ? -1 : 1, start = col == 0 ? 6 : 1, last = col == 0 ? 0 : 7;
            int ny = y + dir;
            if (ny < 0 || ny > 7) continue;
            if (!c->b[ny * 8 + x]) {
                add_move(c, m, &n, s, ny * 8 + x, ny == last ? MF_PROMO : 0);
                if (y == start && !c->b[(y + 2 * dir) * 8 + x]) add_move(c, m, &n, s, (y + 2 * dir) * 8 + x, 0);
            }
            for (int dx = -1; dx <= 1; dx += 2) {
                int nx = x + dx;
                if (nx < 0 || nx > 7) continue;
                int to = ny * 8 + nx;
                if (c->b[to] && PCOL(c->b[to]) != col) add_move(c, m, &n, s, to, ny == last ? MF_PROMO : 0);
                else if (to == c->ep) add_move(c, m, &n, s, to, MF_EP);
            }
        } else if (t == PN || t == PK) {
            const int(*d)[2] = t == PN ? KN : KD;
            for (int i = 0; i < 8; i++) {
                int nx = x + d[i][0], ny = y + d[i][1];
                if (nx < 0 || nx > 7 || ny < 0 || ny > 7) continue;
                int to = ny * 8 + nx;
                if (!c->b[to] || PCOL(c->b[to]) != col) add_move(c, m, &n, s, to, 0);
            }
            if (t == PK) { /* rok */
                int home = col == 0 ? 60 : 4, k = col == 0 ? 1 : 4, q = col == 0 ? 2 : 8;
                if (s == home && !attacked(c, s, !col)) {
                    if ((c->castle & k) && !c->b[s + 1] && !c->b[s + 2] && c->b[s + 3] == PIECE(col, PR) &&
                        !attacked(c, s + 1, !col)) add_move(c, m, &n, s, s + 2, MF_CASTLE);
                    if ((c->castle & q) && !c->b[s - 1] && !c->b[s - 2] && !c->b[s - 3] && c->b[s - 4] == PIECE(col, PR) &&
                        !attacked(c, s - 1, !col)) add_move(c, m, &n, s, s - 2, MF_CASTLE);
                }
            }
        } else {
            for (int i = 0; i < 8; i++) {
                if ((t == PR && i >= 4) || (t == PB && i < 4)) continue;
                for (int k = 1; k < 8; k++) {
                    int nx = x + KD[i][0] * k, ny = y + KD[i][1] * k;
                    if (nx < 0 || nx > 7 || ny < 0 || ny > 7) break;
                    int to = ny * 8 + nx;
                    if (!c->b[to]) add_move(c, m, &n, s, to, 0);
                    else {
                        if (PCOL(c->b[to]) != col) add_move(c, m, &n, s, to, 0);
                        break;
                    }
                }
            }
        }
    }
    return n;
}
static void make_move(Chess *c, Move *m) {
    m->castle = c->castle;
    m->ep = c->ep;
    int col = c->turn;
    c->b[m->to] = m->flags & MF_PROMO ? PIECE(col, PQ) : m->piece;
    c->b[m->from] = 0;
    if (m->flags & MF_EP) c->b[m->to + (col == 0 ? 8 : -8)] = 0;
    if (m->flags & MF_CASTLE) {
        int rf = m->to > m->from ? m->from + 3 : m->from - 4, rt = m->to > m->from ? m->from + 1 : m->from - 1;
        c->b[rt] = c->b[rf];
        c->b[rf] = 0;
    }
    c->ep = PTYPE(m->piece) == PP && iabs(m->to - m->from) == 16 ? (m->from + m->to) / 2 : -1;
    static const u8 corner[4] = {63, 56, 7, 0};
    if (PTYPE(m->piece) == PK) c->castle &= col == 0 ? ~3 : ~12;
    for (int i = 0; i < 4; i++)
        if (m->from == corner[i] || m->to == corner[i]) c->castle &= ~(1 << i);
    c->turn = !col;
}
static void unmake_move(Chess *c, const Move *m) {
    c->turn = !c->turn;
    int col = c->turn;
    c->b[m->from] = m->piece;
    c->b[m->to] = m->flags & MF_EP ? 0 : m->cap;
    if (m->flags & MF_EP) c->b[m->to + (col == 0 ? 8 : -8)] = m->cap;
    if (m->flags & MF_CASTLE) {
        int rf = m->to > m->from ? m->from + 3 : m->from - 4, rt = m->to > m->from ? m->from + 1 : m->from - 1;
        c->b[rf] = c->b[rt];
        c->b[rt] = 0;
    }
    c->castle = m->castle;
    c->ep = m->ep;
}
static int legal_moves(Chess *c, Move *out) {
    static Move tmp[260];
    int n = gen_pseudo(c, tmp), k = 0, col = c->turn;
    Move local[220];
    n = imin(n, 220);
    memcpy(local, tmp, (u64)n * sizeof(Move));
    for (int i = 0; i < n; i++) {
        make_move(c, &local[i]);
        if (!attacked(c, king_sq(c, col), !col)) out[k++] = local[i];
        unmake_move(c, &local[i]);
    }
    return k;
}
static int evaluate(const Chess *c) {
    static const int val[] = {0, 900, 500, 330, 320, 100};
    int score = 0;
    for (int s = 0; s < 64; s++) {
        int p = c->b[s];
        if (!p) continue;
        int t = PTYPE(p), col = PCOL(p), x = s % 8, y = s / 8;
        int v = val[t];
        int cx = x < 4 ? x : 7 - x, cy = y < 4 ? y : 7 - y;
        int home = col == 0 ? y == 7 : y == 0;
        if (t == PN) v += (cx + cy) * 10 - 30 - (home ? 12 : 0);
        else if (t == PB) v += (cx + cy) * 5 - (home ? 10 : 0);
        else if (t == PP) { /* merkez piyonlari degerli, kanat piyonlari degil */
            static const int w[4] = {1, 3, 8, 14};
            v += (col == 0 ? 6 - y : y - 1) * w[cx];
        }
        else if (t == PK) v -= (cx + cy) * 6;
        else if (t == PQ) v += cx + cy - (home ? 0 : 6);
        score += col == c->turn ? v : -v;
    }
    return score;
}
static u64 chess_deadline;
static int search(Chess *c, int depth, int alpha, int beta, int ply) {
    if (depth <= -3 || (depth <= 0 && now_us() > chess_deadline)) return evaluate(c);
    int stand = 0;
    if (depth <= 0) {
        stand = evaluate(c);
        if (stand >= beta) return beta;
        if (stand > alpha) alpha = stand;
    }
    Move m[220];
    int n = gen_pseudo(c, m), col = c->turn, any = 0;
    n = imin(n, 220);
    for (int i = 0; i < n; i++) { /* once tas alan hamleler */
        int best = i;
        for (int j = i + 1; j < n; j++)
            if (m[j].cap && (!m[best].cap || PTYPE(m[j].cap) < PTYPE(m[best].cap))) best = j;
        Move t = m[i];
        m[i] = m[best];
        m[best] = t;
        if (depth <= 0 && !m[i].cap) break;
        make_move(c, &m[i]);
        if (!attacked(c, king_sq(c, col), !col)) {
            any = 1;
            int v = -search(c, depth - 1, -beta, -alpha, ply + 1);
            unmake_move(c, &m[i]);
            if (v >= beta) return beta;
            if (v > alpha) alpha = v;
        } else unmake_move(c, &m[i]);
    }
    if (depth > 0 && !any) return attacked(c, king_sq(c, col), !col) ? -30000 + ply : 0;
    return alpha;
}
static void chess_status(Chess *c) {
    Move m[220];
    int n = legal_moves(c, m);
    int check = attacked(c, king_sq(c, c->turn), !c->turn);
    if (!n) {
        c->over = 1;
        scpy(c->status, check ? (c->turn ? u"Şah mat! Kazandınız." : u"Şah mat! Siyah kazandı.") : u"Pat: berabere.", 64);
    } else if (check) scpy(c->status, c->turn ? u"Şah! Siyah düşünüyor" : u"Şah çekildi! Sıra sizde", 64);
    else scpy(c->status, c->turn ? u"Siyah düşünüyor…" : u"Sıra sizde (beyaz)", 64);
}
static void chess_ai(Chess *c) {
    Move m[220];
    int n = legal_moves(c, m);
    if (!n) { chess_status(c); return; }
    chess_deadline = now_us() + 2500000;
    int best = -100000, bi = 0;
    for (int i = 0; i < n; i++) {
        make_move(c, &m[i]);
        int v = -search(c, 3, -100000, -best + 1, 1);
        unmake_move(c, &m[i]);
        v += (int)(cycles() % 7); /* esit hamlelerde cesitlilik */
        if (v > best) { best = v; bi = i; }
    }
    if (c->nhist < 600) c->hist[c->nhist] = m[bi];
    make_move(c, &c->hist[c->nhist < 600 ? c->nhist++ : 599]);
    chess_status(c);
}
static void chess_open(Win *w, const CH *arg) {
    (void)arg;
    w->no_resize = 1;
    if (w->st) return;
    Chess *c = w->st = xalloc(sizeof(Chess));
    chess_reset(c);
}
static void chess_draw(Win *w, int wd, int h) {
    Chess *c = w->st;
    titlebar(w, u"Satranç", 52);
    int cs = 64, bx = (wd - 8 * cs) / 2, by = 64;
    Move last;
    int has_last = c->nhist > 0;
    if (has_last) last = c->hist[c->nhist - 1];
    for (int s = 0; s < 64; s++) {
        int x = bx + (s % 8) * cs, y = by + (s / 8) * cs;
        int dark = (s % 8 + s / 8) & 1;
        u32 col = dark ? RGB(0xB58863) : RGB(0xF0D9B5);
        if (has_last && (s == last.from || s == last.to)) col = mixrgb(col, RGB(0xF7F769), 0.45f);
        if (s == c->sel) col = mixrgb(col, RGB(0x2F6FDB), 0.45f);
        fill(x, y, cs, cs, col);
        if (c->b[s] && attacked(c, s, !PCOL(c->b[s])) && PTYPE(c->b[s]) == PK)
            circle(x + 32.0f, y + 32.0f, 31, RGBA(0xFF3B30, 110));
        if (c->b[s]) blit(x - 4, y - 9, chess_px[c->b[s] - 1], 72, 72, 255);
        if (c->sel >= 0 && c->targets[s]) {
            if (c->b[s]) ring(x + 32.0f, y + 32.0f, 30, 5, RGBA(0x1D4ED8, 130));
            else circle(x + 32.0f, y + 32.0f, 9, RGBA(0x1D4ED8, 120));
        }
        hit(x, y, cs, cs, 10, s);
    }
    static const CH *files = u"abcdefgh";
    for (int i = 0; i < 8; i++) {
        CH f[2] = {files[i], 0}, r[2] = {(CH)(u'8' - i), 0};
        text(FT(F_M11), bx + i * cs + cs - 10, by + 8 * cs - 16, f, (i & 1) ? RGB(0xF0D9B5) : RGB(0xB58863));
        text(FT(F_M11), bx + 3, by + i * cs + 2, r, (i & 1) ? RGB(0xF0D9B5) : RGB(0xB58863));
    }
    text(FT(F_S14), bx, by + 8 * cs + 18, c->status, T.text);
    button(wd - bx - 230, by + 8 * cs + 12, 110, 28, u"Geri Al", 0, 11, 0);
    button(wd - bx - 110, by + 8 * cs + 12, 110, 28, u"Yeni Oyun", 0, 12, 0);
    (void)h;
}
static void chess_undo(Chess *c) {
    if (!c->nhist || c->think) return;
    do {
        unmake_move(c, &c->hist[--c->nhist]);
    } while (c->nhist && c->turn != 0);
    c->over = 0;
    c->sel = -1;
    chess_status(c);
}
static void chess_click(Win *w, int act, int arg, int x, int y, int btn, int clicks) {
    Chess *c = w->st;
    (void)x; (void)y; (void)btn; (void)clicks;
    if (act == 11) chess_undo(c);
    else if (act == 12) chess_reset(c);
    else if (act == 10 && !c->over && c->turn == 0) {
        if (c->sel >= 0 && c->targets[arg]) {
            Move m[220];
            int n = legal_moves(c, m);
            for (int i = 0; i < n; i++)
                if (m[i].from == c->sel && m[i].to == arg) {
                    if (c->nhist < 599) c->hist[c->nhist] = m[i];
                    make_move(c, &c->hist[c->nhist < 599 ? c->nhist++ : 598]);
                    c->think = 1;
                    c->shown_thinking = 0;
                    break;
                }
            c->sel = -1;
            chess_status(c);
        } else if (c->b[arg] && PCOL(c->b[arg]) == 0) {
            c->sel = arg;
            memset(c->targets, 0, 64);
            Move m[220];
            int n = legal_moves(c, m);
            for (int i = 0; i < n; i++)
                if (m[i].from == arg) c->targets[m[i].to] = 1;
        } else c->sel = -1;
    }
    w->redraw = 1;
}
/* once "dusunuyor" ekrana cizilsin, sonra hesapla */
static void chess_tick(Win *w, u64 t) {
    Chess *c = w->st;
    (void)t;
    if (!c->think || w->anim != AN_NONE) return;
    if (!c->shown_thinking) { c->shown_thinking = 1; w->redraw = 1; return; }
    if (c->over) { c->think = 0; return; }
    chess_ai(c);
    c->think = 0;
    w->redraw = 1;
}
static int chess_key(Win *w, const Key *k) {
    Chess *c = w->st;
    if (k->cmd && fold(k->raw) == u'n') { chess_reset(c); w->redraw = 1; return 1; }
    if (k->cmd && fold(k->raw) == u'z') { chess_undo(c); w->redraw = 1; return 1; }
    return 0;
}
static int chess_command(Win *w, int cmd) {
    Chess *c = w->st;
    if (cmd == C_NEW_GAME || cmd == C_NEW) { chess_reset(c); w->redraw = 1; return 1; }
    if (cmd == C_UNDO) { chess_undo(c); w->redraw = 1; return 1; }
    return 0;
}
static void chess_menus(Win *w, Menu *file, Menu *edit, Menu *view) {
    Chess *c = w->st;
    (void)view;
    menu_add(file, u"Yeni Oyun", C_NEW_GAME, u"⌘N", 0);
    menu_add(edit, u"Hamleyi Geri Al", C_UNDO, u"⌘Z", c->nhist ? 0 : MI_OFF);
}
