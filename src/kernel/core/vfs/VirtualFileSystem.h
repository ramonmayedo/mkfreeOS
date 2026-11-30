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

#ifndef VIRTUALFILESYSTEM_H
#define VIRTUALFILESYSTEM_H
#include "../../defines/types.h"
#include "RootNamespace.h"

class IVirtualMount;
class IProcessHandleObject;

//VFS — fachada delgada. Owner del RootNamespace interno; cada mount
//(DeviceNamespace, VolumeMount, ...) se auto-registra
//aqui desde su initialize(). Todas las ops (openAsHandle + namespace ops)
//son one-liners al root — el dispatch por prefijo vive en RootNamespace.
//El dispatch de sysFileSystem (opcodes cmf*) vive en handlers/filesystem.cc.
class VirtualFileSystem {
public:
    VirtualFileSystem();
    void initialize();
    void addMount(IVirtualMount* mount);
    IProcessHandleObject* openAsHandle(const char* path, int flags);

    //Ops de namespace — thin forwarders al root.
    bool create(const char* path)                     { return root.create(path); }
    bool mkdir (const char* path)                     { return root.mkdir(path); }
    bool remove(const char* path)                     { return root.remove(path); }
    bool rename(const char* from, const char* to)     { return root.rename(from, to); }

private:
    RootNamespace root;
};

#endif
