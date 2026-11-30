//Demo: cliente AF_LOCAL/SOCK_STREAM que conecta a "/svc/echo", envia "hello"
//y espera la respuesta echo.

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

int main() {
    int s = socket(AF_LOCAL, SOCK_STREAM, 0);
    if (s < 0) { printf("[CLI] socket() fallo\n"); return 1; }

    struct sockaddr addr;
    addr.sa_family = AF_LOCAL;
    strcpy(addr.sa_data, "/svc/echo");

    if (connect(s, &addr, sizeof(addr)) < 0) { printf("[CLI] connect fallo\n"); close(s); return 1; }
    printf("[CLI] conectado a /svc/echo (fd=%d)\n", s);

    const char *msg = "hello";
    int sent = send(s, msg, 5, 0);
    printf("[CLI] send %d bytes\n", sent);

    char buf[64] = {0};
    int n = recv(s, buf, sizeof(buf) - 1, 0);
    if (n < 0) { printf("[CLI] recv fallo n=%d\n", n); close(s); return 1; }
    buf[n] = 0;
    printf("[CLI] recibi %d bytes: '%s'\n", n, buf);

    close(s);
    return 0;
}
