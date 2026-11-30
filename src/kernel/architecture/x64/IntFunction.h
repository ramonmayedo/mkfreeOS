#ifndef INTFUNCTION64_H
#define INTFUNCTION64_H
#include "../../defines/types.h"

extern "C" {
    void c_passint();
    void c_int_timer();
    void c_lapic_timer();
    void c_ipi_reschedule();
    void c_int_keyboard();
    void c_int_disk0();
    void c_int_disk1();
    void c_gp();
    void c_page_fault();
    void c_syscall();
    void c_mouse_ps2();
    void c_bootCpus();
    //Declarados con u64 ya que en x64 los punteros de pila son de 64 bits.
    void switch_context(u64* prev_kesp_ptr, u64 next_kesp);
    void thread_start_asm();
    void kernel_thread_exit();
}

#endif
