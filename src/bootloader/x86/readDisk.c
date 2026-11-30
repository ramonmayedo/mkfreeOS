typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
void outb(u32 addr, u8 value);
u8 inb(u32 addr);
u16 inw(u32 addr);
int waitDisk();
void initCommand(u32 adevice, u32 ablock, u32 asectorCount);
int readSector(u32 device, u32 ablock, u32 asectorCount, char *abuffer);

int _main(){
    //Bucle dinamico: cubre los 3016 sectores reservados al kernel en image.asm
    //(sectores 56..3071). Necesario porque el linker.ld salta a 0x200000 para .data,
    //con un gap de ~1MB relleno de ceros — sin cubrir ese rango, .data no llega a RAM
    //y globales como `virtualMemory = &g_vmManager` quedan a NULL.
    u32 sector = 56;
    char *dst = (char*)0x100000;
    u32 remaining = 3016;
    while (remaining > 0) {
        u32 chunk = (remaining > 255) ? 255 : remaining;
        readSector(0, sector, chunk, dst);
        sector += chunk;
        dst += chunk * 512;
        remaining -= chunk;
    }
    asm("mov $0x000FFF0,%esp");
    asm("ljmp $0x18,$0x100000"); //Se salta a la entrada del codigo del kernel
    return 0;
}
void outb(u32 addr, u8 value) {
    asm("movb %0,%%al" : "=m"(value));
    asm("mov %0,%%dx" : "=m"(addr));
    asm("outb %al, %dx");
}

u8 inb(u32 addr) {
    u8 value;
    asm("mov %0,%%dx" : "=m"(addr));
    asm("inb %dx,%al");
    asm("movb %%al,%0" : "=m"(value));
    return value;
}

u16 inw(u32 addr){
  u16 value;
  asm("mov %0,%%dx" :"=m"(addr));
  asm("inw %dx, %ax");
  asm("movw %%ax,%0" :"=m"(value));
  return value;
}

//Bulk PIO — rep insw batch. 1 instruccion vs count iteraciones de inw.
//QEMU emula el rep como un solo evento, no count individuales -> speedup 10-50x.
static inline void insw(u16 port, void *buf, u32 count) {
    asm volatile("cld\n\t"
                 "rep insw"
                 : "+D"(buf), "+c"(count)
                 : "d"(port)
                 : "memory");
}

int waitDisk() {
    while (inb(0x3F6) & 0x80);
    return 0;
}

void initCommand(u32 adevice, u32 ablock, u32 asectorCount) {
    //Se espera que el dipositivo 1 este desocupado
    waitDisk();
    //Byte 0
    outb(0x1F0 + 0x1, 0x0);
    //byte 1
    outb(0x1F0 + 0x2, asectorCount);
    //byte 2
    outb(0x1F0 + 0x3, (u8) ablock);
    //byte 3
    outb(0x1F0 + 0x4, (u8) (ablock >> 8));
    //byte 4
    outb(0x1F0 + 0x5, (u8) (ablock >> 16));
    //byte 5
    u8 mask = (u8) ((ablock & 0x0F000000) >> 24) | adevice << 4 | 0xE0;
    outb(0x1F0 + 0x6, mask);

}

int readSector(u32 device, u32 ablock, u32 asectorCount, char *abuffer) {
    initCommand(device, ablock, asectorCount);
    //byte 7 comando = 0x1F0 lectura
    outb((0x1F0 + 0x7), 0x20);
    for (u32 s = 0; s < asectorCount; s++) {
        waitDisk();
        while (!(inb(0x1F0 + 0x7) & 0x08));
        insw(0x1F0, abuffer, 256);   //256 words = 1 sector — batch en 1 rep insw
        abuffer += 512;
    }
    return asectorCount;
}
