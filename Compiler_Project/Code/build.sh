#!/bin/bash

cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1
mkdir -p ../build || exit 1
gcc -Wall -ggdb ../Code/main.c -o ../build/jive
ret_val=$?
if [ "$ret_val" -ne 0 ]; then
    echo "ERROR: Failed to build" >&2
    exit "$ret_val"
fi

echo "Build successful!"
echo "=== TEST ON EXAMPLE8.JIVE ==="

../build/jive ../Jive_Programs/example8.jive -o ../build/example8.asm
ret_val=$?
if [ "$ret_val" -ne 0 ]; then
    echo "ERROR: Compiler returned an error compiling example8.jive" >&2
    exit "$ret_val"
fi

nasm -f elf64 ../build/example8.asm -o ../build/example8.o || exit 1
ld ../build/example8.o -o ../build/example8 || exit 1
exec ../build/example8
