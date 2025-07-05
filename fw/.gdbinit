file "./build/altimeter.elf"

target extended-remote :3333

load
break main

continue
