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

#include "VirtualFileSystem.h"
#include "../../contracts/filesystem/IVirtualMount.h"

VirtualFileSystem::VirtualFileSystem() {}

void VirtualFileSystem::initialize() {
    root.initialize();
}

void VirtualFileSystem::addMount(IVirtualMount* mount) {
    root.addMount(mount);
}

IProcessHandleObject* VirtualFileSystem::openAsHandle(const char* path, int flags) {
    return root.open(path, flags);
}
