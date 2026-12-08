/* Local HTTP bridge. Serves the UI and runs whitelisted scenarios with execv (no shell).
 * Handles one request at a time, so experiments never disturb each other. */
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#define MAX (1 << 18)

static void put(int fd, const char *p, size_t n) {
    while (n) { ssize_t w = write(fd, p, n); if (w <= 0) return; p += w; n -= w; }
}
static void reply(int fd, const char *status, const char *type, const char *body, size_t n) {
    char h[256];
    int len = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
                       "Connection: close\r\n\r\n", status, type, n);
    put(fd, h, len);
    put(fd, body, n);
}
static void json(int fd, const char *status, const char *s) {
    reply(fd, status, "application/json", s, strlen(s));
}

static int host_ok(const char *req) {
    const char *render_host = getenv("RENDER_EXTERNAL_HOSTNAME");
    char expected[512];

    if (render_host && *render_host) {
        snprintf(expected, sizeof expected, "Host: %s\r\n", render_host);
        if (strstr(req, expected)) return 1;
    }

    return strstr(req, "Host: 127.0.0.1:8080\r\n") ||
           strstr(req, "Host: localhost:8080\r\n");
}

static void file(int fd, const char *path, const char *type) {
    static char b[1 << 21];
    FILE *f = fopen(path, "rb");
    if (!f) { json(fd, "404 Not Found", "{\"error\":\"file missing\"}"); return; }
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    reply(fd, "200 OK", type, b, n);
}
/* copy the value of key from the query; only short alphanumeric values pass */
static int param(const char *q, const char *key, char *out) {
    size_t k = strlen(key);
    for (const char *p = q; p; p = strchr(p, '&'), p = p ? p + 1 : NULL)
        if (!strncmp(p, key, k) && p[k] == '=') {
            size_t n = strspn(p + k + 1, "abcdefghijklmnopqrstuvwxyz0123456789");
            const char end = p[k + 1 + n];
            if (!n || n > 8 || (end && end != '&')) return 0;
            memcpy(out, p + k + 1, n);
            out[n] = 0;
            return 1;
        }
    return 0;
}
static void run(int fd, const char *q) {
    static const char *spec[][6] = {
        {"race", "mode", "threads", "iters"}, {"pc", "mode", "threads", "iters", "buffer"},
        {"dining", "mode", "iters"}, {"rw", "mode", "threads"}, {"bench", "threads", "iters", "reps"}};
    char v[6][9], sc[9], flag[9], *argv[8] = {"./race2fix"};
    int a = 1, s = -1;
    if (param(q, "scenario", sc))
        for (int i = 0; i < 5; i++) if (!strcmp(sc, spec[i][0])) s = i;
    if (s < 0) { json(fd, "400 Bad Request", "{\"error\":\"unknown scenario\"}"); return; }
    argv[a++] = sc;
    for (int i = 1; i < 6 && spec[s][i]; i++) {
        if (!param(q, spec[s][i], v[i])) { json(fd, "400 Bad Request", "{\"error\":\"bad or missing parameter\"}"); return; }
        argv[a++] = v[i];
    }
    if (s < 4 && param(q, "slow", flag) && !strcmp(flag, "1")) argv[a++] = "slow";
    if (param(q, "tsan", flag) && !strcmp(flag, "1")) argv[0] = "./race2fix_tsan";

    int p[2];
    if (pipe(p)) { json(fd, "500 Internal Server Error", "{\"error\":\"pipe\"}"); return; }
    pid_t pid = fork();
    if (pid == 0) {
        dup2(p[1], 1); dup2(p[1], 2); close(p[0]); close(p[1]); close(fd);
        alarm(30); /* kills a run that takes too long */
        execv(argv[0], argv);
        perror("execv (did you run make?)");
        _exit(3);
    }
    close(p[1]);
    static char out[MAX], body[MAX * 6 + 128];
    char chunk[4096];
    size_t n = 0;
    ssize_t r;
    while ((r = read(p[0], chunk, sizeof chunk)) > 0) {
        if (n + r > MAX) { /* keep the newest output, where RESULT is */
            size_t drop = n + r - MAX;
            memmove(out, out + drop, n - drop);
            n -= drop;
        }
        memcpy(out + n, chunk, r);
        n += r;
    }
    close(p[0]);
    int st = 0;
    if (pid < 0 || waitpid(pid, &st, 0) < 0) st = 3 << 8;
    int code = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    size_t m = sprintf(body, "{\"exit\":%d,\"log\":\"", code);
    for (size_t i = 0; i < n; i++) {
        unsigned char c = out[i];
        if (c == '"' || c == '\\') { body[m++] = '\\'; body[m++] = c; }
        else if (c < 32 || c > 126) m += sprintf(body + m, "\\u%04x", c);
        else body[m++] = c;
    }
    strcpy(body + m, "\"}");
    json(fd, code == 2 ? "400 Bad Request" : (code == 0 || code == 1 || code == 66) ? "200 OK"
         : "500 Internal Server Error", body);
}
int main(void) {
    signal(SIGPIPE, SIG_IGN);

    const char *port_env = getenv("PORT");
    char *end = NULL;
    long port = 8080;

    if (port_env && *port_env) {
        port = strtol(port_env, &end, 10);

        if (!end || *end || port < 1 || port > 65535) {
            fprintf(stderr, "Invalid PORT value\n");
            return 1;
        }
    }

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        return 1;
    }

    int on = 1;
    struct sockaddr_in a = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_ANY)
    };

    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 8)) {
        perror("bridge");
        close(s);
        return 1;
    }

    printf("Race2Fix bridge listening on port %ld\n", port);
    fflush(stdout);

    for (;;) {
        int fd = accept(s, NULL, NULL);
        if (fd < 0) continue;

        struct timeval tv = { .tv_sec = 2 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

        char req[4096], method[8], url[512];
        size_t n = 0;
        ssize_t r;

        req[0] = 0;

        while (n < sizeof req - 1 &&
               !strstr(req, "\r\n\r\n") &&
               (r = read(fd, req + n, sizeof req - 1 - n)) > 0) {
            n += r;
            req[n] = 0;
        }

        if (sscanf(req, "%7s %511s", method, url) != 2) {
            close(fd);
            continue;
        }

        if (!host_ok(req))
            json(fd, "403 Forbidden", "{\"error\":\"bad host\"}");

        else if (!strcmp(url, "/api/health"))
            json(fd, "200 OK", "{\"ok\":true}");

        else if (!strcmp(method, "POST") && !strncmp(url, "/api/run?", 9)) {
            if (strstr(req, "X-Race2Fix: 1"))
                run(fd, url + 9);
            else
                json(fd, "403 Forbidden", "{\"error\":\"missing header\"}");
        }

        else if (!strncmp(url, "/csv?name=", 10) ||
                 !strncmp(url, "/doc?name=", 10)) {
            const char *nm = url + 10;
            size_t len = strspn(nm,
                "abcdefghijklmnopqrstuvwxyz0123456789_-.");

            int csv = url[1] == 'c';

            if (!len || len > 80 || nm[len] || nm[0] == '.' ||
                strstr(nm, "..") ||
                !strstr(nm, csv ? ".csv" : ".")) {
                json(fd, "400 Bad Request", "{\"error\":\"bad name\"}");
            } else {
                char path[128];
                snprintf(path, sizeof path, "%s/%.80s",
                         csv ? "results/benchmarks" : "docs", nm);

                file(fd, path,
                     csv ? "text/csv" : "text/plain; charset=utf-8");
            }
        }

        else if (!strcmp(url, "/"))
            file(fd, "frontend/dist/index.html",
                 "text/html; charset=utf-8");

        else if (!strcmp(url, "/app.js"))
            file(fd, "frontend/dist/app.js", "text/javascript");

        else
            json(fd, "404 Not Found", "{\"error\":\"not found\"}");

        close(fd);
    }
}
