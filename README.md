# EDOS-tar
A simplified tar program for Elf-DOS based on [microtar](https://github.com/rxi/microtar), a lightweight tar library written in ANSI C. The tar utility was compiled with the [ELFC](https://github.com/fourstix/ELFC) C compiler for the [Elf-DOS](https://github.com/arhefner/ELF-DOS) operating system, written by Tony Hefner.

Platform
--------
The `tar` command was written to run on a 1802 minicomputer running the Elf-DOS operating system, such as the [1802-Mini](https://github.com/dmadole/1802-Mini) by David Madole the [SpareTimeGizmos SBC1802 Cosmac MicroSystem](https://github.com/SpareTimeGizmos/SBC1802) by Robert Armstrong, the [Pico/Elf v2](https://bobkuczewski.github.io/Mike-Riley-ElfEmulation/picoelf.html) by Mike Riley or the [AVI Elf-II](https://github.com/awasson/AVI-ELF-II) by Andrew Wasson, Josh Bensadon *et al*.

A lot of information and software for Elf-DOS and 1802 MiniComputers can be found in the [COSMAC ELF Group](https://groups.io/g/cosmacelf) at groups.io.

Microtar
---------
The tar program is a simple archive program for Elf-DOS based on the [microtar](https://github.com/rxi/microtar) lightweight tar library.  The microtar library is an ANSI C library and was modified for use with [Elf-DOS](https://github.com/arhefner/ELF-DOS) and compiled with the [ELFC](https://github.com/fourstix/ELFC) C compiler.

The Elf-DOS version of tar can be used to list, create or extract archive files.  The Elf-DOS version of tar ignores special files, such as sub-directories, hidden files and system files, and does not support recursion.

Detailed information about the microtar lightweight tar library can be found at [Microtar Wikipage](https://deepwiki.com/rxi/microtar).

Syntax
------------
## tar
**Usage:**<br/>
__List Archive:__ tar -t[v|f] *archive*<br/>
__Create Archive:__ tar -c[v|f] *archive* \* | [path] | [[file1][file2]...]<br/>
__Extract Archive:__ tar -x[v|f|] *archive* [path]<br/>
