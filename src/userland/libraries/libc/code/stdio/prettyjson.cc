#include "../../includes/prettyjson.h"
#include "../../includes/unistd.h"
#include "../../includes/string.h"

//Pretty-printer JSON con colores ANSI. Sin dependencias externas —
//solo write() + strlen(). Extraido de userland/system/cat.cc para
//que ps, cat y futuras tools compartan formato.
//
//Colores: keys = cian brillante (\x1b[96m), strings = verde (\x1b[92m),
//         numeros/literales = amarillo (\x1b[93m).

#define STDOUT 1

static void wstr(const char* s) { write(STDOUT, s, strlen(s)); }
static void wn(const char* s, int n) { write(STDOUT, s, n); }
static void windent(int depth) {
    for (int i = 0; i < depth; i++) wstr("  ");
}

int prettyJsonSkipWs(const char* buf, int i, int len) {
    while (i < len) {
        char c = buf[i];
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') break;
        i++;
    }
    return i;
}

void prettyJson(const char* buf, int len) {
    int depth = 0;
    int i = 0;
    while (i < len) {
        char c = buf[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') { i++; continue; }

        if (c == '{' || c == '[') {
            wn(&c, 1);
            i++;
            //Contenedor vacio: cerrar en la misma linea.
            int j = prettyJsonSkipWs(buf, i, len);
            if (j < len && (buf[j] == '}' || buf[j] == ']')) {
                wn(&buf[j], 1);
                i = j + 1;
                continue;
            }
            depth++;
            wstr("\n");
            windent(depth);
            continue;
        }
        if (c == '}' || c == ']') {
            if (depth > 0) depth--;
            wstr("\n");
            windent(depth);
            wn(&c, 1);
            i++;
            continue;
        }
        if (c == ',') {
            wn(&c, 1);
            wstr("\n");
            windent(depth);
            i++;
            continue;
        }
        if (c == ':') {
            wstr(": ");
            i++;
            continue;
        }
        if (c == '"') {
            //Leer el string entero (con soporte basico de escape).
            int start = i;
            i++;
            while (i < len && buf[i] != '"') {
                if (buf[i] == '\\' && i + 1 < len) i += 2;
                else i++;
            }
            if (i < len) i++;    //incluir el " final
            //Peek: si el proximo non-ws es ':', era una key.
            int j = prettyJsonSkipWs(buf, i, len);
            bool isKey = (j < len && buf[j] == ':');
            wstr(isKey ? "\x1b[96m" : "\x1b[92m");
            wn(&buf[start], i - start);
            wstr("\x1b[0m");
            continue;
        }
        //Numeros / literales (true, false, null). Amarillo. Leer hasta separador.
        if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' ||
            c == 't' || c == 'f' || c == 'n') {
            int start = i;
            while (i < len) {
                char d = buf[i];
                if (d == ',' || d == '}' || d == ']' || d == ':' ||
                    d == ' ' || d == '\t' || d == '\n' || d == '\r') break;
                i++;
            }
            wstr("\x1b[93m");
            wn(&buf[start], i - start);
            wstr("\x1b[0m");
            continue;
        }
        //Char inesperado: emit raw y avanzar (defensive).
        wn(&c, 1);
        i++;
    }
    wstr("\n");
}
