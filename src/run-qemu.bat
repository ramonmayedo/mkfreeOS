"C:\Program Files\qemu\qemu-system-x86_64.exe" ^
    -accel tcg ^
    -machine pc,smm=off ^
    -cpu qemu64 ^
    -smp cpus=2,cores=2,threads=1,sockets=1 ^
    -m 512M ^
    -drive file="%~dp0build\x86-debug\imagebuilder\x86\disk.img",format=raw,if=ide,index=0,media=disk ^
    -drive file="%~dp0disk.img",format=raw,if=ide,index=1,media=disk ^
    -boot order=c ^
    -vga std ^
    -serial file:serial.log ^
    -debugcon file:debugcon.log ^
    -no-reboot ^
    -no-shutdown ^
    -d cpu_reset,guest_errors ^
    -D qemu.log ^
    -monitor stdio

pause
