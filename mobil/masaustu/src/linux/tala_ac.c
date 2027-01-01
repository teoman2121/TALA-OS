/* xdg-open yerine: yolu ya da adresi TALA masaustune iletir.   tala-ac <yol|adres>
 * tala-ac --bildirim <baslik> <metin>: masaustu bildirimi. tala-ac --komut <metin>: deneme komutlari */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static int gonder(const char *s) {
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    const char *r = getenv("XDG_RUNTIME_DIR");
    int f = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (!r || f < 0 || snprintf(a.sun_path, sizeof a.sun_path, "%s/tala.sock", r) >= (int)sizeof a.sun_path) return 1;
    return sendto(f, s, strlen(s), 0, (struct sockaddr *)&a, sizeof a) < 0;
}
static int onalti(int c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }
int main(int n, char **v) {
    char m[PATH_MAX + 16], yol[PATH_MAX], temiz[PATH_MAX];
    if (n < 2) return 2;
    if (!strcmp(v[1], "--bildirim")) { snprintf(m, sizeof m, "BILDIRIM %s\n%s", n > 2 ? v[2] : "", n > 3 ? v[3] : ""); return gonder(m); }
    if (!strcmp(v[1], "--komut") && n > 2) return gonder(v[2]);
    const char *s = v[1];
    if (!strncmp(s, "file://", 7)) { /* %20 vb. cozulur */
        int k = 0;
        for (s = strchr(s + 7, '/') ? strchr(s + 7, '/') : ""; *s && k < PATH_MAX - 1; s++) {
            if (*s == '%' && onalti(s[1]) >= 0 && onalti(s[2]) >= 0) { temiz[k++] = (char)(onalti(s[1]) << 4 | onalti(s[2])); s += 2; }
            else temiz[k++] = *s;
        }
        temiz[k] = 0;
        s = temiz;
    }
    if (!strstr(s, "://") && strncmp(s, "mailto:", 7) && realpath(s, yol)) s = yol;
    snprintf(m, sizeof m, "AC %s", s);
    return gonder(m);
}
