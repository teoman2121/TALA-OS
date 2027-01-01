/* org.freedesktop.Notifications hizmeti: tarayicinin ve Linux uygulamalarinin bildirimleri TALA'nin Bildirim Merkezi'ne gider.
 * D-Bus ilk bildirimde kendisi baslatir. */
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static const char XML[] =
    "<node><interface name='org.freedesktop.Notifications'>"
    "<method name='GetCapabilities'><arg type='as' direction='out'/></method>"
    "<method name='Notify'><arg type='s' direction='in'/><arg type='u' direction='in'/><arg type='s' direction='in'/><arg type='s' direction='in'/>"
    "<arg type='s' direction='in'/><arg type='as' direction='in'/><arg type='a{sv}' direction='in'/><arg type='i' direction='in'/><arg type='u' direction='out'/></method>"
    "<method name='CloseNotification'><arg type='u' direction='in'/></method>"
    "<method name='GetServerInformation'><arg type='s' direction='out'/><arg type='s' direction='out'/><arg type='s' direction='out'/><arg type='s' direction='out'/></method>"
    "<signal name='NotificationClosed'><arg type='u'/><arg type='u'/></signal></interface></node>";

static void gonder(const char *uyg, const char *baslik, const char *metin) {
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    char m[3000], duz[1200];
    int k = 0, f = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    for (int ic = 0; *metin && k < (int)sizeof duz - 1; metin++) { /* <b> gibi isaretler ve satir sonlari atilir */
        if (*metin == '<') ic = 1;
        else if (*metin == '>' && ic) ic = 0;
        else if (!ic) duz[k++] = *metin == '\n' ? ' ' : *metin;
    }
    duz[k] = 0;
    snprintf(m, sizeof m, "BILDIRIM %.300s\n%s\n%.100s", baslik, duz, uyg);
    snprintf(a.sun_path, sizeof a.sun_path, "%s/tala.sock", g_get_user_runtime_dir());
    sendto(f, m, strlen(m), 0, (struct sockaddr *)&a, sizeof a);
    close(f);
}
static void cagri(GDBusConnection *b, const char *kim, const char *yol, const char *ara, const char *ad, GVariant *p, GDBusMethodInvocation *c, void *v) {
    static guint32 no;
    (void)b; (void)kim; (void)yol; (void)ara; (void)v;
    if (!strcmp(ad, "Notify")) {
        const char *uyg, *ikon, *bas, *met;
        guint32 eski;
        g_variant_get(p, "(&su&s&s&sasa{sv}i)", &uyg, &eski, &ikon, &bas, &met, NULL, NULL, NULL);
        gonder(uyg, bas, met);
        g_dbus_method_invocation_return_value(c, g_variant_new("(u)", eski ? eski : ++no));
    } else if (!strcmp(ad, "GetCapabilities")) {
        const char *s[] = {"body", NULL};
        g_dbus_method_invocation_return_value(c, g_variant_new("(^as)", s));
    } else if (!strcmp(ad, "GetServerInformation")) g_dbus_method_invocation_return_value(c, g_variant_new("(ssss)", "TALA-OS", "TALA", "1", "1.2"));
    else g_dbus_method_invocation_return_value(c, NULL);
}
static const GDBusInterfaceVTable V = {.method_call = cagri};
static void baglandi(GDBusConnection *b, const char *ad, void *v) {
    (void)ad; (void)v;
    GDBusNodeInfo *n = g_dbus_node_info_new_for_xml(XML, NULL);
    g_dbus_connection_register_object(b, "/org/freedesktop/Notifications", n->interfaces[0], &V, NULL, NULL, NULL);
}
static void kayboldu(GDBusConnection *b, const char *ad, void *v) { (void)b; (void)ad; g_main_loop_quit(v); }
int main(void) {
    GMainLoop *l = g_main_loop_new(NULL, FALSE);
    g_bus_own_name(G_BUS_TYPE_SESSION, "org.freedesktop.Notifications", G_BUS_NAME_OWNER_FLAGS_NONE, baglandi, NULL, kayboldu, l, NULL);
    g_main_loop_run(l);
    return 0;
}
