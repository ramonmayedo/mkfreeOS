#ifndef CONIO_H
#define CONIO_H

//Caracteres utiles (compat con codigo antiguo que los usa para gets/puts).
#define CAR_JMPLINE       0x0A
#define CAR_RETCURSOR     0x0D
#define CAR_ATTRIBUTE     0x07
#define CAR_BACKSPACE     0x08

//Cursor visible — valores para _setcursortype (semantica DOS).
#define _NOCURSOR         0
#define _NORMALCURSOR     1
#define _SOLIDCURSOR      2

//---- Entrada -------------------------------------------------------------
int  getch (void);          //Lee una tecla sin eco (bloqueante).
int  getche(void);          //Lee una tecla con eco a stdout.
int  kbhit (void);          //1 si hay tecla pendiente; 0 en caso contrario.

//---- Cursor --------------------------------------------------------------
//Coordenadas 0-based *relativas a la ventana activa* (default = pantalla completa).
void gotoxy(int x, int y);
int  wherex(void);
int  wherey(void);

//---- Pantalla ------------------------------------------------------------
void clrscr (void);         //Limpia la ventana activa; cursor a (0,0) de la ventana.
void clreol (void);         //Limpia desde cursor hasta el borde derecho de la ventana.
void delline(void);         //Borra la linea actual; sube el resto de la ventana.
void insline(void);         //Inserta linea en blanco en la posicion actual.

//---- Colores -------------------------------------------------------------
void textcolor     (int color);   //Foreground.
void textbackground(int color);   //Background.
void textattr      (int attr);    //fg = attr & 0xF, bg = (attr >> 4) & 0xF.

//---- Cursor visible ------------------------------------------------------
void _setcursortype(int type);

//---- Ventana de texto ----------------------------------------------------
//Establece un rectangulo activo (coord absolutas, inclusivas). gotoxy/clrscr/
//clreol/delline/insline y el wrap de putchar respetan el rectangulo.
void window(int left, int top, int right, int bottom);

//---- Diagnostico (mkfree-specific) --------------------------------------
//Escribe "[USR pid=X] msg val=N" al debugcon del kernel.
//msg debe ser un string null-terminated en memoria userspace valida.
void klog(const char *msg, int val);

#endif
