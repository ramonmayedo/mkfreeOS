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

//POSIX <sched.h> — impl mínima. sched_yield rutea a cmpYieldThread, que
//llama a schedule() en el kernel (deactivate + pickNext + activate).

#include "../includes/sched.h"
#include "../includes/syscall.h"

//SYNC con src/kernel/core/syscall/abi/AdminProcessAbi.h.
enum { cmpYieldThread = 18 };

int sched_yield(void) {
    return (int) sysCall_1(sysAdminProcess, cmpYieldThread);
}
