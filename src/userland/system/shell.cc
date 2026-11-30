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
#include <string.h>
#include <memory.h>
#include <stdlib.h>
#include <dirent.h>
#include <unistd.h>

#define MAX_ARGS 16

static char dirPath[255];

//---- Command table ---------------------------------------------------------
//Dispatch declarativo: la tabla lista {name, kind, elf_path?}. `kind` clasifica
//el tipo de handler (builtin vs distintas variantes de spawn); el switch en
//scanLine ejecuta segun kind. Menos duplicacion que la cascada de else if.

enum CommandKind {
    //Builtins
    CMD_CLEAR,       //emite ANSI CSI 2J + H
    CMD_CD,          //cambia dirPath

    //Spawn sin arg
    CMD_HELP, CMD_REBOOT, CMD_DATE, CMD_SYNC, CMD_UNAME, CMD_PS,

    //Spawn con dirPath fijo
    CMD_LS, CMD_EXEC, CMD_MKDIR, CMD_MV, CMD_RM, CMD_RMDIR, CMD_PWD,

    //Spawn con "resto de linea" como 1 arg
    CMD_CAT, CMD_HEXDUMP, CMD_TOUCH, CMD_STAT, CMD_HEAD, CMD_TAIL, CMD_WC,
    CMD_ECHO, CMD_SLEEP, CMD_KILL, CMD_CP, CMD_GREP,

    CMD_UNKNOWN,
};

struct Command {
    const char* name;
    CommandKind kind;
    const char* elf;   //null si es builtin
};

static const Command COMMANDS[] = {
    //Builtins
    { "clear",   CMD_CLEAR,   0                          },
    { "cd",      CMD_CD,      0                          },
    //Sin arg
    { "help",    CMD_HELP,    "a/system/bin/help.elf"    },
    { "reboot",  CMD_REBOOT,  "a/system/bin/reset.elf"   },
    { "date",    CMD_DATE,    "a/system/bin/time.elf"    },
    { "sync",    CMD_SYNC,    "a/system/bin/sync.elf"    },
    { "uname",   CMD_UNAME,   "a/system/bin/uname.elf"   },
    { "ps",      CMD_PS,      "a/system/bin/ps.elf"      },
    //Con dirPath fijo
    { "ls",      CMD_LS,      "a/system/bin/rd.elf"      },
    { "exec",    CMD_EXEC,    "a/system/bin/exec.elf"    },
    { "mkdir",   CMD_MKDIR,   "a/system/bin/mdir.elf"    },
    { "mv",      CMD_MV,      "a/system/bin/move.elf"    },
    { "rm",      CMD_RM,      "a/system/bin/delete.elf"  },
    { "rmdir",   CMD_RMDIR,   "a/system/bin/deldir.elf"  },
    { "pwd",     CMD_PWD,     "a/system/bin/pwd.elf"     },
    //Con "resto de linea" como 1 arg
    { "cat",     CMD_CAT,     "a/system/bin/cat.elf"     },
    { "hexdump", CMD_HEXDUMP, "a/system/bin/hexdump.elf" },
    { "touch",   CMD_TOUCH,   "a/system/bin/touch.elf"   },
    { "stat",    CMD_STAT,    "a/system/bin/stat.elf"    },
    { "head",    CMD_HEAD,    "a/system/bin/head.elf"    },
    { "tail",    CMD_TAIL,    "a/system/bin/tail.elf"    },
    { "wc",      CMD_WC,      "a/system/bin/wc.elf"      },
    { "echo",    CMD_ECHO,    "a/system/bin/echo.elf"    },
    { "sleep",   CMD_SLEEP,   "a/system/bin/sleep.elf"   },
    { "kill",    CMD_KILL,    "a/system/bin/kill.elf"    },
    { "cp",      CMD_CP,      "a/system/bin/cp.elf"      },
    { "grep",    CMD_GREP,    "a/system/bin/grep.elf"    },
};

static const Command* lookup(const char* name) {
    for (unsigned i = 0; i < sizeof(COMMANDS)/sizeof(COMMANDS[0]); i++)
        if (strcmp(COMMANDS[i].name, name) == 0) return &COMMANDS[i];
    return 0;
}

//---- Input read ------------------------------------------------------------
//Lee una linea sin echo. El eco es responsabilidad del terminal (LineEditor).
//El shell solo acumula bytes hasta \n. Backspace se maneja por defensa: el
//LineEditor local ya lo procesa antes de enviar la linea completa, asi que
//normalmente no llegara al shell — pero si un caller envia bytes uno a uno,
//este bloque mantiene la semantica de "borrar el ultimo char".
static int readLine(char *line, int max) {
    int n = 0;
    while (n < max - 1) {
        int c = getchar();
        if (c == EOF) return -1;
        if (c == CAR_JMPLINE) break;
        if (c == CAR_BACKSPACE) {
            if (n > 0) n--;
            continue;
        }
        line[n++] = (char) c;
    }
    line[n] = 0;
    return n;
}

//---- Spawn helpers ---------------------------------------------------------
//execv_io(path, argv, 0, 1) pasa fd0 y fd1 propios (los que el terminal nos
//dio via socketpair) como stdin/stdout del hijo. Sin esto el hijo naceria
//sin stdio — el kernel ya no hereda automaticamente.

//Ejecuta un programa por path con (name, extra1, tokens...). extra1 puede
//ser NULL si el comando no requiere argumento fijo. tokens = resto de argv
//(strtok con el mismo separador).
static void spawn(const char* path, const char* name, char* extra1, char* sep) {
    char* childArgv[MAX_ARGS + 1];
    int n = 0;
    childArgv[n++] = (char*) name;
    if (extra1) childArgv[n++] = extra1;
    char* tok;
    while ((tok = strtok(0, sep)) != 0 && n < MAX_ARGS)
        childArgv[n++] = tok;
    childArgv[n] = 0;
    int pid = execv_io(path, childArgv, 0, 1);
    if (pid <= 0) printf("Failed to spawn process\n");
    else          waitpid(pid, 0, 0);
}

//Variante para cat/hexdump: el argumento es "el resto de la linea" como un
//solo string (permite paths con espacios, aunque strtok no lo soporta).
static void spawnWithLine(const char* path, const char* name, const char* argLine) {
    if (!argLine || !*argLine) {
        printf("usage: %s <path>\n", name);
        return;
    }
    char* arg = new char[strlen(argLine) + 1];
    strcpy(arg, argLine);
    char* childArgv[3] = { (char*) name, arg, 0 };
    int pid = execv_io(path, childArgv, 0, 1);
    if (pid <= 0) printf("Failed to spawn process\n");
    else          waitpid(pid, 0, 0);
    delete[] arg;
}

//---- cd builtin ------------------------------------------------------------
//Cambia dirPath. Maneja "." (no-op), ".." (subir un nivel), rutas absolutas
//(prefijo '/' o 'a/'), y relativas al cwd. Sin fallback silencioso a
//"opendir(path) directo" — el original teletransportaba a otra ubicacion si
//por casualidad el ultimo segmento coincidia con un dir en root.
static void changeDir(const char* path) {
    if (!path || !*path) return;

    char newPath[255];
    newPath[0] = 0;

    if (strcmp(path, ".") == 0) return;
    if (strcmp(path, "..") == 0) {
        strcpy(newPath, dirPath);
        int n = strlen(newPath);
        while (n > 0 && newPath[n - 1] != '/') n--;
        if (n > 0) n--;   //quita el '/' final del path resultante
        newPath[n] = 0;
    } else if (path[0] == '/' || (path[0] == 'a' && path[1] == '/')) {
        //Absoluto (empieza con '/' o 'a/').
        strcpy(newPath, path);
    } else {
        //Relativo al cwd.
        strcpy(newPath, dirPath);
        int n = strlen(newPath);
        if (n > 0 && newPath[n - 1] != '/') newPath[n++] = '/';
        strcpy(newPath + n, path);
    }

    DIR* d = opendir(newPath);
    if (!d) {
        printf("Directory not found: \"%s\"\n", newPath);
        return;
    }
    closedir(d);
    strcpy(dirPath, newPath);
}

//---- Line dispatch ---------------------------------------------------------

static int scanLine(char *line) {
    char sep[] = " ";
    char* tok = strtok(line, sep);
    if (!tok) return 0;

    const Command* cmd = lookup(tok);
    CommandKind kind = cmd ? cmd->kind : CMD_UNKNOWN;

    switch (kind) {
        case CMD_CLEAR:
            //Builtin: erase-display + cursor-home. El terminal interpreta
            //los CSI 'J' y 'H' (ver Terminal::ansiDispatch).
            printf("\x1b[2J\x1b[H");
            break;

        case CMD_CD: {
            char* target = strtok(0, sep);
            if (target) changeDir(target);
            break;
        }

        //Programas que consumen "resto de linea" como 1 arg unico (path con
        //espacios). Solo tools de 1 argumento — cp/grep/echo requieren
        //multiples argvs y van por el path spawn+strtok abajo.
        case CMD_CAT:
        case CMD_HEXDUMP:
        case CMD_TOUCH:
        case CMD_STAT:
        case CMD_HEAD:
        case CMD_TAIL:
        case CMD_WC:
        case CMD_SLEEP:
        case CMD_KILL:
            spawnWithLine(cmd->elf, cmd->name, line + strlen(tok) + 1);
            break;

        //Programas sin arg extra, o con N argvs via strtok.
        //Sin arg: help, reboot, date, sync, uname, ps.
        //Multi-arg: echo, cp, grep (spawn helper hace strtok de tokens sueltos).
        case CMD_HELP:
        case CMD_REBOOT:
        case CMD_DATE:
        case CMD_SYNC:
        case CMD_UNAME:
        case CMD_PS:
        case CMD_ECHO:
        case CMD_CP:
        case CMD_GREP:
            spawn(cmd->elf, cmd->name, 0, sep);
            break;

        //Programas que reciben dirPath como primer arg fijo.
        case CMD_LS:
        case CMD_EXEC:
        case CMD_MKDIR:
        case CMD_MV:
        case CMD_RM:
        case CMD_RMDIR:
        case CMD_PWD:
            spawn(cmd->elf, cmd->name, dirPath, sep);
            break;

        case CMD_UNKNOWN:
            printf("Unknown command \"%s\"\n", tok);
            break;
    }
    return 0;
}

//---- main ------------------------------------------------------------------

int main(int argc, char *argv[]) {
    (void) argc; (void) argv;
    char line[255];

    dirPath[0] = 0;
    while (1) {
        memset(line, 0, sizeof(line));
        //Prompt bash-style: [path] $  con path en verde brillante y $ en cian.
        printf("[\x1b[92m%s\x1b[0m] \x1b[36m$\x1b[0m ", dirPath);
        if (readLine(line, sizeof(line)) < 0) exit(0);
        scanLine(line);
    }
    return 0;
}
