#!/bin/sh
# sfa_fix.exe (sakura-flamingo-archives-fix): one static Windows .exe, from sfa_fix.c.
# From Git Bash on the PC:
#   MSYS_NO_PATHCONV=1 docker run --rm --label watchdog.max=300 --memory=1g \
#     -v "<this repository>:/p" ps2x-mingw:1 sh /p/tools/build.sh
# ps2x-mingw:1 = the Dockerfile of ibara360's tools/ps2extract
# (github.com/PaulAtreides67/ibara360): docker build -t ps2x-mingw:1 <ibara360>/tools/ps2extract
# The .exe lands in tools/bin.
set -e
cd /p/tools
mkdir -p bin
x86_64-w64-mingw32-gcc -O2 -s -static -std=c99 -municode -Wall -Wextra \
	-D__USE_MINGW_ANSI_STDIO=1 -o bin/sfa_fix.exe sfa_fix.c
ls -l bin/sfa_fix.exe
