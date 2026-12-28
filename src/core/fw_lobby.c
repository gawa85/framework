/* fw_lobby.c - Sala de espera sobre el canal FW__LINK_CHAN_LOBBY (confiable).
 *   cliente -> servidor: 'N' nombre | 'R' 0/1
 *   servidor -> todos:   'T' n { par(2) listo(1) largo(1) nombre } | 'G' texto
 * El servidor es quien manda: la lista que ven todos es la suya. */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define SLOTS   2
#define PLAYERS 33
#define NAME    32

typedef struct { int32_t peer; bool ready; char name[NAME]; } Player;

typedef struct {
    Player  p[PLAYERS]; int32_t n;
    char    my_name[NAME];
    bool    my_ready, started;
    char    start_text[FW_LINK_MAX_MESSAGE];
} Lobby;

static Lobby LB[SLOTS];

static Lobby *S(void) { int32_t s = fw__link_slot(); return &LB[s >= 0 && s < SLOTS ? s : 0]; }

static Player *find(Lobby *l, int32_t peer)
{
    for (int32_t i = 0; i < l->n; i++) if (l->p[i].peer == peer) return &l->p[i];
    return NULL;
}

static Player *add(Lobby *l, int32_t peer)
{
    Player *p = find(l, peer);
    if (p || l->n == PLAYERS) return p;
    p = &l->p[l->n++];
    memset(p, 0, sizeof *p);
    p->peer = peer;
    snprintf(p->name, NAME, "jugador %d", (int)peer);
    return p;
}

/* el servidor siempre figura primero, con lo suyo */
static void host_self(Lobby *l)
{
    Player *me = find(l, FW_LINK_SERVER);
    if (!me && l->n < PLAYERS) {
        memmove(&l->p[1], &l->p[0], (size_t)l->n * sizeof *l->p);
        l->n++;
        me = &l->p[0];
        memset(me, 0, sizeof *me);
        me->peer = FW_LINK_SERVER;
        snprintf(me->name, NAME, "jugador %d", (int)FW_LINK_SERVER);
    }
    if (!me) return;
    if (l->my_name[0]) snprintf(me->name, NAME, "%s", l->my_name);
    me->ready = l->my_ready;
}

static void share(Lobby *l)
{
    if (!fw__link_is_host()) return;
    host_self(l);
    uint8_t m[FW_LINK_MAX_MESSAGE];
    int32_t pos = 2, count = 0;
    m[0] = 'T';
    for (int32_t i = 0; i < l->n; i++) {
        int32_t len = (int32_t)strlen(l->p[i].name);
        if (pos + 4 + len > (int32_t)sizeof m) break;
        m[pos] = (uint8_t)l->p[i].peer; m[pos + 1] = (uint8_t)(l->p[i].peer >> 8);
        m[pos + 2] = l->p[i].ready; m[pos + 3] = (uint8_t)len;
        memcpy(m + pos + 4, l->p[i].name, (size_t)len);
        pos += 4 + len; count++;
    }
    m[1] = (uint8_t)count;
    for (int32_t k = 0; k < fw__link_peer_count(); k++) fw__link_send_raw(fw__link_peer(k), FW__LINK_CHAN_LOBBY, m, pos, true);
}

static void tell_server(Lobby *l)
{
    if (fw__link_is_host()) { share(l); return; }
    if (!fw__link_me()) return;
    uint8_t m[2 + NAME] = { 'N' };
    int32_t len = (int32_t)strlen(l->my_name);
    memcpy(m + 1, l->my_name, (size_t)len);
    if (len) fw__link_send_raw(FW_LINK_SERVER, FW__LINK_CHAN_LOBBY, m, 1 + len, true);
    uint8_t r[2] = { 'R', l->my_ready };
    fw__link_send_raw(FW_LINK_SERVER, FW__LINK_CHAN_LOBBY, r, 2, true);
}

static void on_message(int32_t slot, int32_t peer, const uint8_t *d, int32_t n)
{
    Lobby *l = &LB[slot];
    if (n < 1) return;
    if (fw__link_is_host()) {
        Player *p = add(l, peer);
        if (!p) return;
        if (d[0] == 'N') { int32_t len = n - 1 < NAME - 1 ? n - 1 : NAME - 1; memcpy(p->name, d + 1, (size_t)len); p->name[len] = '\0'; }
        else if (d[0] == 'R' && n >= 2) p->ready = d[1] != 0;
        share(l);
        return;
    }
    if (d[0] == 'T' && n >= 2) {
        int32_t count = d[1], pos = 2;
        l->n = 0;
        for (int32_t i = 0; i < count && pos + 4 <= n && l->n < PLAYERS; i++) {
            Player *p = &l->p[l->n++];
            p->peer = d[pos] | d[pos + 1] << 8;
            p->ready = d[pos + 2] != 0;
            int32_t len = d[pos + 3];
            if (pos + 4 + len > n) { l->n--; break; }
            if (len > NAME - 1) len = NAME - 1;
            memcpy(p->name, d + pos + 4, (size_t)len);
            p->name[len] = '\0';
            pos += 4 + d[pos + 3];
        }
    } else if (d[0] == 'G') {
        int32_t len = n - 1 < (int32_t)sizeof l->start_text - 1 ? n - 1 : (int32_t)sizeof l->start_text - 1;
        memcpy(l->start_text, d + 1, (size_t)len);
        l->start_text[len] = '\0';
        l->started = true;
    }
}

static void on_joined(int32_t slot, int32_t peer)
{
    Lobby *l = &LB[slot];
    if (fw__link_is_host()) { add(l, peer); share(l); }
    else tell_server(l);                                       /* recien aceptado: nombre y listo */
}

static void on_reset(int32_t slot);

static void on_gone(int32_t slot, int32_t peer)
{
    Lobby *l = &LB[slot];
    if (!fw__link_is_host() && peer == FW_LINK_SERVER) { on_reset(slot); return; }
    Player *p = find(l, peer);
    if (p) { *p = l->p[--l->n]; }
    if (fw__link_is_host()) share(l);
}

static void on_reset(int32_t slot)
{
    Lobby *l = &LB[slot];
    l->n = 0;
    l->started = false;
    l->start_text[0] = '\0';
}

static const FwLinkChannel k_channel = { on_message, on_joined, on_gone, on_reset };

static bool lobby_init(void)
{
    memset(LB, 0, sizeof LB);
    fw__link_register(FW__LINK_CHAN_LOBBY, &k_channel);
    return true;
}

const FwSubsystem fw__lobby_subsystem = { .name = "lobby", .init = lobby_init };

/* ---- API ---------------------------------------------------------------- */
FW_API void FW_CALL fw_lobby_set_name(const char *name)
{
    FW_CHECK_INIT_VOID();
    Lobby *l = S();
    snprintf(l->my_name, NAME, "%s", name ? name : "");
    tell_server(l);
}

FW_API void FW_CALL fw_lobby_set_ready(FwBool ready)
{
    FW_CHECK_INIT_VOID();
    Lobby *l = S();
    l->my_ready = ready != 0;
    tell_server(l);
}

FW_API int32_t FW_CALL fw_lobby_count(void)
{
    FW_CHECK_INIT(0);
    Lobby *l = S();
    if (fw__link_is_host()) host_self(l);
    return l->n;
}

FW_API int32_t FW_CALL fw_lobby_player(int32_t index)
{
    FW_CHECK_INIT(0);
    Lobby *l = S();
    if (fw__link_is_host()) host_self(l);
    return index >= 0 && index < l->n ? l->p[index].peer : 0;
}

FW_API const char *FW_CALL fw_lobby_name(int32_t peer)
{
    FW_CHECK_INIT("");
    Player *p = find(S(), peer);
    return p ? p->name : "";
}

FW_API FwBool FW_CALL fw_lobby_is_ready(int32_t peer)
{
    FW_CHECK_INIT(FW_FALSE);
    Player *p = find(S(), peer);
    return p && p->ready;
}

FW_API FwBool FW_CALL fw_lobby_all_ready(void)
{
    FW_CHECK_INIT(FW_FALSE);
    Lobby *l = S();
    if (fw__link_is_host()) host_self(l);
    if (l->n < 2) return FW_FALSE;
    for (int32_t i = 0; i < l->n; i++) if (!l->p[i].ready) return FW_FALSE;
    return FW_TRUE;
}

FW_API void FW_CALL fw_lobby_start(const char *text)
{
    FW_CHECK_INIT_VOID();
    if (!fw__link_is_host()) { fw__set_error("fw_lobby_start: solo el servidor arranca la partida"); return; }
    Lobby *l = S();
    snprintf(l->start_text, sizeof l->start_text, "%s", text ? text : "");
    l->started = true;
    uint8_t m[FW_LINK_MAX_MESSAGE];
    int32_t len = (int32_t)strlen(l->start_text);
    if (len > FW_LINK_MAX_MESSAGE - 1) len = FW_LINK_MAX_MESSAGE - 1;
    m[0] = 'G';
    memcpy(m + 1, l->start_text, (size_t)len);
    for (int32_t k = 0; k < fw__link_peer_count(); k++) fw__link_send_raw(fw__link_peer(k), FW__LINK_CHAN_LOBBY, m, 1 + len, true);
}

FW_API FwBool      FW_CALL fw_lobby_started(void) { FW_CHECK_INIT(FW_FALSE); return S()->started; }
FW_API const char *FW_CALL fw_lobby_start_text(void) { FW_CHECK_INIT(""); return S()->start_text; }
