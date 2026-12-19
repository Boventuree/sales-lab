/* Tiny local server for the Sales lab dashboard.
   Serves index.html at /  and orders.json at /api/orders
   Windows:  gcc server.c -o server -lws2_32     then: server
   Linux/Mac: gcc server.c -o server              then: ./server
   Open http://localhost:8080 in your browser. Ctrl+C to stop. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET sock_t;
#define CLOSE closesocket
#else
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
typedef int sock_t;
#define CLOSE close
#endif

#define PORT 8080

static void send_file(sock_t c, const char *path, const char *type)
{
    FILE *f = fopen(path, "rb");
    char head[256];
    if (!f) {
        const char *msg = "HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\nConnection: close\r\n\r\nNot found";
        send(c, msg, (int)strlen(msg), 0);
        return;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *body = malloc(size);
    fread(body, 1, size, f);
    fclose(f);

    sprintf(head, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n"
                  "Cache-Control: no-store\r\nConnection: close\r\n\r\n", type, size);
    send(c, head, (int)strlen(head), 0);
    send(c, body, (int)size, 0);
    free(body);
}

int main(void)
{
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof yes);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* only this computer can open it */

    if (bind(s, (struct sockaddr *)&addr, sizeof addr) != 0 || listen(s, 10) != 0) {
        printf("Could not start on port %d (is something else using it?)\n", PORT);
        return 1;
    }
    printf("Sales lab running at http://localhost:%d  (Ctrl+C to stop)\n", PORT);

    for (;;) {
        sock_t c = accept(s, NULL, NULL);
        char req[2048] = {0};
        recv(c, req, sizeof req - 1, 0);

        char path[256] = "/";
        sscanf(req, "GET %255s", path);
        printf("GET %s\n", path);

        if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)
            send_file(c, "index.html", "text/html; charset=utf-8");
        else if (strcmp(path, "/api/orders") == 0)
            send_file(c, "orders.json", "application/json");
        else
            send_file(c, "", "text/plain"); /* 404 */

        CLOSE(c);
    }
}
