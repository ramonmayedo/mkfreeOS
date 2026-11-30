/*Copyright (C) 2019  Ram�n Mayedo Morales (mkfreeos@gmail.com)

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

#ifndef CWINDOW_H
#define CWINDOW_H
#include <basics/grect.h>
#include <basics/cstring.h>
#include <basics/isurface.h>

class CClient;

//CWindow (Client Window): handle client-side de una ventana del server.
//NO es un widget — es un handle limpio: wid + surface + rect + caption/icon.
//El futuro widget toolkit vivira DENTRO de un CWindow via composicion (no
//herencia). Apps que no usan widgets (terminal, juegos, motores low-level)
//pueden crear un CWindow, obtener su surface, y escribir SHM directo.
//
//Lifecycle:
//    CWindow w(x, y, W, H);   //solo local
//    w.attach(client);         //handshake -> attached=true
//    w.show();
//    ...
//    w.detach();  o  ~w();    //destruye ventana remota + libera surface local
class CWindow {
public:
    CWindow(int x, int y, int width, int height);
    ~CWindow();

    //Handshake con el server: createWindow + setSurface + envio de
    //caption/iconPath (si ya estaban seteados como miembros).
    //Post-condicion: attached() == true si tuvo exito.
    void attach(CClient* client);
    //Destruye la ventana en el server + libera surface local. Idempotente.
    void detach();
    //Muestra la ventana. Requiere attach previo.
    void show();

    //Setters de propiedades: si no hay attach, solo guardan; tras attach
    //envian al server inmediatamente.
    void setCaption(const char* c);
    void setIconPath(const char* p);

    //Accessors
    bool         attached() const { return _attached; }
    ISurface*    surface()  const { return _surface; }
    ISurface*    getSurface() const { return _surface; }   //alias compat
    const Grect& rect() const { return _rect; }
    CClient*     client()   const { return _client; }
    //Terminal_w lo llama en onResize para reemplazar el surface tras un
    //resize server-side. Owna el nuevo, borra el anterior.
    void         setSurface(ISurface* s);
    //Transfiere ownership del surface actual al llamador y deja _surface=0
    //sin liberar. Uso: envolver el surface actual en un decorador
    //(ej. BufferedSurface) sin caer en el auto-delete de setSurface — el
    //patrón getSurface() + setSurface(new Wrapper(raw)) libera raw antes de
    //que Wrapper lo consuma (use-after-free). Aquí: takeSurface() +
    //setSurface(new Wrapper(raw)).
    ISurface*    takeSurface() { ISurface* s = _surface; _surface = 0; return s; }

    //Payload de propiedades — publico por conveniencia (apps las asignan
    //antes de attach y attach() las envia).
    int    wid;         //-1 hasta attach
    string caption;
    string iconPath;

private:
    CClient*  _client;
    ISurface* _surface;
    Grect     _rect;
    bool      _attached;
};

#endif
