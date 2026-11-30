#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

//Layout matching Terminal::init(800, 600) con Terminus 8x16 sep=2.
//  cols = 800 / (8+2) = 80
//  rows = 600 / 16    = 37
static const int ROWS            = 37;
static const int BYTES_PER_ROW   = 16;
static const int CONTENT_ROWS    = ROWS - 2;                        //35
static const int BYTES_PER_PAGE  = CONTENT_ROWS * BYTES_PER_ROW;    //560

//Short-read loop — el driver FS puede devolver menos de lo pedido; sin este
//loop la ultima fila salta a EOF antes de tiempo.
static int fillRow(int fd, unsigned char* buf) {
    int total = 0;
    while (total < BYTES_PER_ROW) {
        int n = read(fd, buf + total, BYTES_PER_ROW - total);
        if (n <= 0) break;
        total += n;
    }
    return total;
}

//Imprime una fila hex+ASCII (formato hexdump -C) posicionada en screenRow.
static void drawHexRow(int screenRow, int fileOffset, unsigned char* buf, int n) {
    printf("\x1b[%d;1H", screenRow);
    printf("%08x  ", fileOffset);
    for (int i = 0; i < BYTES_PER_ROW; i++) {
        if (i < n) printf("%02x ", buf[i]);
        else       printf("   ");
        if (i == 7) printf(" ");                //separador entre los 2 grupos de 8
    }
    printf(" |");
    for (int i = 0; i < n; i++) {
        char c = (buf[i] >= 0x20 && buf[i] < 0x7f) ? (char) buf[i] : '.';
        putchar(c);
    }
    for (int i = n; i < BYTES_PER_ROW; i++) putchar(' ');
    printf("|");
}

//Redibuja pagina completa: clear + header + body + status + cursor al prompt.
static void drawPage(int fd, const char* path, int fileSize, int page, int totalPages) {
    printf("\x1b[2J\x1b[H");
    //Header (row 1) en blanco brillante.
    printf("\x1b[1;1H\x1b[97mhexdump: %s   %d B   page %d/%d\x1b[0m",
           path, fileSize, page + 1, totalPages);

    //Body (rows 2..36).
    int pageStart = page * BYTES_PER_PAGE;
    lseek(fd, pageStart, SEEK_SET);
    unsigned char buf[BYTES_PER_ROW];
    for (int r = 0; r < CONTENT_ROWS; r++) {
        int off = pageStart + r * BYTES_PER_ROW;
        if (off >= fileSize) break;
        int n = fillRow(fd, buf);
        if (n <= 0) break;
        drawHexRow(2 + r, off, buf, n);
    }

    //Status bar (row 37): navegacion + offset + prompt. Prompt al final —
    //ahi caera el echo del LineEditor cuando el usuario teclee su comando.
    printf("\x1b[%d;1H\x1b[90m[\x1b[97mn\x1b[90m]ext [\x1b[97mp\x1b[90m]rev "
           "[\x1b[97mg\x1b[90m]top [\x1b[97mG\x1b[90m]end [\x1b[97mq\x1b[90m]uit"
           "    offset 0x%x/0x%x  > \x1b[0m",
           ROWS, pageStart, fileSize);
}

//Lee stdin hasta '\n'; devuelve el primer char no-espacio, o '\n' si Enter solo.
static int readCommand() {
    char c;
    int first = 0;
    while (true) {
        int n = read(0, &c, 1);
        if (n <= 0) return 'q';                 //EOF del stdin -> salir
        if (c == '\n') break;
        if (!first && c != ' ') first = c;
    }
    return first ? first : '\n';
}

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: hexdump <path>\n"); return 1; }
    int fd = open(argv[1], O_RDONLY);
    if (fd <= 0) { printf("hexdump: cannot open %s\n", argv[1]); return 1; }

    int fileSize = (int) lseek(fd, 0, SEEK_END);
    if (fileSize <= 0) {
        printf("hexdump: empty or unreadable\n");
        close(fd);
        return 1;
    }
    int totalPages = (fileSize + BYTES_PER_PAGE - 1) / BYTES_PER_PAGE;

    int page = 0;
    while (true) {
        drawPage(fd, argv[1], fileSize, page, totalPages);
        int cmd = readCommand();
        if (cmd == 'q') break;
        if (cmd == 'n' || cmd == '\n') { if (page < totalPages - 1) page++; }
        else if (cmd == 'p')           { if (page > 0)              page--; }
        else if (cmd == 'g')             page = 0;
        else if (cmd == 'G')             page = totalPages - 1;
        //otros chars: redibuja (barato) — sirve como "refresh".
    }

    close(fd);
    //Devolver terminal limpio al shell — el prompt siguiente sale arriba.
    printf("\x1b[2J\x1b[H");
    return 0;
}
