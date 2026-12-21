/* fw_net_sockets.c - FwNetApi con los sockets del sistema operativo.
 * Windows: Winsock2. Linux/macOS: sockets POSIX. Todo no bloqueante. */
#include "../fw_backend.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#  include <winsock2.h>
#  include <ws2tcpip.h>
typedef SOCKET sock_t;
#  define BAD_SOCK      INVALID_SOCKET
#  define close_sock    closesocket
#  define WOULD_BLOCK() (WSAGetLastError() == WSAEWOULDBLOCK)
#  define IN_PROGRESS() (WSAGetLastError() == WSAEWOULDBLOCK || WSAGetLastError() == WSAEINPROGRESS)
#  define SEND_FLAGS    0
#else
#  include <sys/types.h>
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <netinet/tcp.h>
#  include <netdb.h>
#  include <fcntl.h>
#  include <unistd.h>
#  include <errno.h>
#  include <sys/select.h>
typedef int sock_t;
#  define BAD_SOCK      (-1)
#  define close_sock    close
#  define WOULD_BLOCK() (errno == EWOULDBLOCK || errno == EAGAIN)
#  define IN_PROGRESS() (errno == EINPROGRESS)
#  ifdef MSG_NOSIGNAL
#    define SEND_FLAGS  MSG_NOSIGNAL                /* sin SIGPIPE si el otro corto */
#  else
#    define SEND_FLAGS  0
#  endif
#endif

#define MAX_SOCKS 256
static sock_t g_socks[MAX_SOCKS];                   /* indice + 1 = numero para el nucleo */
static bool   g_used[MAX_SOCKS];
static bool   g_started;

static bool startup(void)
{
    if (g_started) return true;
#ifdef _WIN32
    WSADATA w;
    if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return false;
#endif
    g_started = true;
    return true;
}

static int32_t store(sock_t s)
{
    for (int32_t i = 0; i < MAX_SOCKS; i++)
        if (!g_used[i]) { g_used[i] = true; g_socks[i] = s; return i + 1; }
    close_sock(s);
    return 0;
}

static sock_t get(int32_t id) { return id > 0 && id <= MAX_SOCKS && g_used[id - 1] ? g_socks[id - 1] : BAD_SOCK; }

static void nonblocking(sock_t s)
{
#ifdef _WIN32
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);   /* mensajes chicos: sin demora */
}

static int32_t n_listen(void *self, int32_t port)
{
    (void)self;
    if (!startup()) return 0;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == BAD_SOCK) return 0;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((unsigned short)port);
    if (bind(s, (struct sockaddr *)&a, sizeof a) != 0 || listen(s, 16) != 0) { close_sock(s); return 0; }
    nonblocking(s);
    return store(s);
}

static int32_t n_accept(void *self, int32_t listener)
{
    (void)self;
    sock_t l = get(listener);
    if (l == BAD_SOCK) return 0;
    sock_t s = accept(l, NULL, NULL);
    if (s == BAD_SOCK) return 0;
    nonblocking(s);
    return store(s);
}

static int32_t n_connect(void *self, const char *host, int32_t port)
{
    (void)self;
    if (!startup() || !host) return 0;
    char ps[16];
    snprintf(ps, sizeof ps, "%d", (int)port);
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) return 0;
    sock_t s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == BAD_SOCK) { freeaddrinfo(res); return 0; }
    nonblocking(s);
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);
    if (r != 0 && !IN_PROGRESS()) { close_sock(s); return 0; }
    return store(s);
}

static int32_t n_connect_status(void *self, int32_t id)
{
    (void)self;
    sock_t s = get(id);
    if (s == BAD_SOCK) return -1;
    fd_set w, e;
    FD_ZERO(&w); FD_ZERO(&e);
    FD_SET(s, &w); FD_SET(s, &e);
    struct timeval tv = { 0, 0 };
    if (select((int)s + 1, NULL, &w, &e, &tv) <= 0) return 0;
    int err = 0;
    socklen_t len = sizeof err;
    getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &len);
    return err == 0 && FD_ISSET(s, &w) ? 1 : -1;
}

static int32_t n_send(void *self, int32_t id, const void *data, int32_t len)
{
    (void)self;
    sock_t s = get(id);
    if (s == BAD_SOCK) return -1;
    int r = (int)send(s, (const char *)data, len, SEND_FLAGS);
    if (r < 0) return WOULD_BLOCK() ? 0 : -1;
    return r;
}

static int32_t n_recv(void *self, int32_t id, void *buf, int32_t cap)
{
    (void)self;
    sock_t s = get(id);
    if (s == BAD_SOCK) return -1;
    int r = (int)recv(s, (char *)buf, cap, 0);
    if (r == 0) return -1;                          /* el otro cerro */
    if (r < 0) return WOULD_BLOCK() ? 0 : -1;
    return r;
}

static void n_close(void *self, int32_t id)
{
    (void)self;
    sock_t s = get(id);
    if (s == BAD_SOCK) return;
    close_sock(s);
    g_used[id - 1] = false;
}

const FwNetApi fw__net_sockets = {
    n_listen, n_accept, n_connect, n_connect_status, n_send, n_recv, n_close,
};
