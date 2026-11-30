/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include <stdio.h>
#include <conio.h>

//Colores del layout de la ayuda:
//  CMD  = comando (cian brillante)
//  ARG  = argumentos <foo> (amarillo)
//  DESC = descripcion (gris claro)
//  HDR  = header (blanco brillante)
#define CMD  "\x1b[96m"
#define ARG  "\x1b[93m"
#define DESC "\x1b[37m"
#define HDR  "\x1b[97m"
#define RST  "\x1b[0m"

#define LINES_PER_PAGE 20

struct HelpEntry {
    const char* cmd;
    const char* args;
    const char* desc;
};

//27 comandos ordenados alfabeticamente. Un array declarativo facilita
//paginar sin duplicar layout — cada entry es una fila.
static const HelpEntry ENTRIES[] = {
    { "cat",     "<path>",        "Print file contents"            },
    { "cd",      "<path>",        "Change working directory"       },
    { "clear",   "",              "Clear the screen"               },
    { "cp",      "<src> <dst>",   "Copy a file"                    },
    { "date",    "",              "Show current time"              },
    { "echo",    "<text>",        "Print text"                     },
    { "exec",    "<program>",     "Run a program"                  },
    { "grep",    "<pat> <file>",  "Find lines matching pattern"    },
    { "head",    "[-n N] <file>", "First N lines (default 10)"     },
    { "help",    "",              "Show this help"                 },
    { "hexdump", "<path>",        "Dump file as hex + ASCII"       },
    { "kill",    "<tid>",         "Terminate a thread by id"       },
    { "ls",      "<path>",        "List files and directories"     },
    { "mkdir",   "<name>",        "Create a new directory"         },
    { "mv",      "<src> <dst>",   "Move or rename a file"          },
    { "ps",      "",              "List running processes"         },
    { "pwd",     "",              "Print working directory"        },
    { "reboot",  "",              "Restart the computer"           },
    { "rm",      "<path>",        "Delete a file"                  },
    { "rmdir",   "<path>",        "Delete a directory recursively" },
    { "sleep",   "<seconds>",     "Pause for N seconds"            },
    { "stat",    "<path>",        "Show file size"                 },
    { "sync",    "",              "Flush disk cache"               },
    { "tail",    "[-n N] <file>", "Last N lines (default 10)"      },
    { "touch",   "<path>",        "Create empty file"              },
    { "uname",   "",              "Print system info"              },
    { "wc",      "<file>",        "Count lines / words / bytes"    },
};

static void printHeader() {
    printf(" " HDR "Command   Args            Description" RST "\n");
}

//Prompt "More" invertido en la parte inferior. Devuelve false si el
//usuario apreto 'q'/'Q' — el caller aborta el listado.
static bool waitForNext() {
    printf("\x1b[7m-- More -- Enter/Space=next, q=quit --\x1b[0m ");
    //Sin fflush explicito: printf de la libc mkfree flushea automatico en \n,
    //y aqui no hay \n. Si el terminal no muestra el prompt, agregar fflush(stdout).
    int c = getchar();
    //Borrar la linea del prompt: \r al inicio, ANSI CSI 2K limpia toda la linea.
    printf("\r\x1b[2K");
    return !(c == 'q' || c == 'Q');
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        //Modo `help <command>` — MVP: sin ayuda por-comando.
        printf(" No help available for \"%s\"\n", argv[1]);
        return 0;
    }

    int total = (int)(sizeof(ENTRIES) / sizeof(ENTRIES[0]));
    int printed = 0;
    printHeader();

    for (int i = 0; i < total; i++) {
        printf(" " CMD "%-8s" RST " " ARG "%-14s" RST " " DESC "%s" RST "\n",
               ENTRIES[i].cmd, ENTRIES[i].args, ENTRIES[i].desc);
        printed++;
        //Si llenamos la pagina y aun quedan mas, pedir tecla.
        if (printed >= LINES_PER_PAGE && i + 1 < total) {
            if (!waitForNext()) break;
            printHeader();
            printed = 0;
        }
    }
    return 0;
}
