#ifndef CLOCKABI_H
#define CLOCKABI_H

//SYNC WITH: userspace stubs que despachen ioctl al reloj RTC.
//Subcomandos del driver Clock.

enum eCommandClock {
    cmtGetTimeU32    = 1,
    cmtGetMonotonicMs = 2   //ms desde arranque del kernel; wrap ~49 dias
};

#endif
