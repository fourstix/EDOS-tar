# EDOS-tar
A simplified tar program for Elf-DOS based on [microtar](https://github.com/rxi/microtar), a lightweight tar library written in ANSI C. The tar utility was compiled with the [ELFC](https://github.com/fourstix/ELFC) C compiler for the [Elf-DOS](https://github.com/arhefner/ELF-DOS) operating system, written by Tony Hefner.

Platform
--------
The `tar` command was written to run on a 1802 minicomputer running the Elf-DOS operating system, such as the [1802-Mini](https://github.com/dmadole/1802-Mini) by David Madole, the [SpareTimeGizmos SBC1802 Cosmac MicroSystem](https://github.com/SpareTimeGizmos/SBC1802) by Robert Armstrong, the [Pico/Elf v2](https://bobkuczewski.github.io/Mike-Riley-ElfEmulation/picoelf.html) by Mike Riley or the [AVI Elf-II](https://github.com/awasson/AVI-ELF-II) by Andrew Wasson, Josh Bensadon *et al*.

A lot of information and software for Elf-DOS and 1802 Minicomputers can be found in the [COSMAC ELF Group](https://groups.io/g/cosmacelf) at groups.io.

Microtar
---------
The tar program is a simple archive program for Elf-DOS based on the [microtar](https://github.com/rxi/microtar) lightweight tar library.  The microtar library is an ANSI C library and was modified for use with [Elf-DOS](https://github.com/arhefner/ELF-DOS) and compiled with the [ELFC](https://github.com/fourstix/ELFC) C compiler.

The Elf-DOS version of tar can be used to list, create or extract archive files.  The Elf-DOS version of tar ignores special files, such as sub-directories, hidden files and system files, and does not support recursion. Elf-DOS tar only supports archives as files, and always requires an archive file name.

Detailed information about the microtar lightweight tar library can be found at [Microtar Wikipage](https://deepwiki.com/rxi/microtar).

Syntax
------------
## tar
**Usage:**<br/>
__List Archive:__ tar -t[v|f] *archive*<br/>
__Create Archive:__ tar -c[v|f] *archive* \* | path | file1 [file2]...<br/>
__Extract Archive:__ tar -x[v|f] *archive* [path]<br/>

**Functional Description**

<table>
</tr><th>Function</th><th>&nbsp;Options&nbsp;</th><th>Name</th><th>Arguments</th></tr>
<tr><td>List</td><td>-t | -tf</td><td rowspan="6">archive</td><td rowspan="2">(None)</td></tr>
<tr><td>Verbose List</td><td>-tv | -tvf</td></tr>
<tr><td>Create</td><td>-c | -cf</td><td rowspan="2">* | path | file1&nbsp;[file2]&nbsp;...</td></tr>
<tr><td>Verbose Create</td><td>-cv | -cvf</td></tr>
<tr><td>Extract</td><td>-x | -xf</td><td rowspan="2">[path]</td></tr>
<tr><td>Verbose Extract</td><td>-xv | -xvf</td></tr>
</table>

**Notes:**
- The `t`, `c` and `x` options cannot be combined.
- The `v` option will cause progress messages to be printed.
- The `f` (file archive) option is always considered as true, whether specified or not.
- Elf-DOS tar always requires an archive file name to be specified.
- All command functions require the name of the archive file immediately after the options.
- The create function must have an argument after the archive name consisting of either an asterisk `*`, a directory *path* or a list of files.
- The `*` argument represents all files int the current directory.
- The *path* argument represents all the files in the directory given.
- The file list is a list of file names to be added individually.
- The extract function may have a *path* argument, for the directory where the files are extracted.
- If the *path* argument is `*` or no path is specified, the files are extracted in the current directory.

Repository Contents
-------------------

* **/src/**  -- Source files for Elf-DOS tar.
  * build.bat - Windows batch file to compile source file with ElfC into a binary file.
  * microtar.h - Microtar header file for Elf-DOS tar.
  * microtar.c - Microtar source file for Elf-DOS tar.
  * tar.c - source file e for Elf-DOS tar.
* **/bin/**  -- Binary file for Elf-DOS tar.
  * tar -- Binary file for tar archive program.

License Information
-------------------

This code is public domain under the MIT License, but please buy me a beverage if you use this and we meet someday (Beerware).

References to any products, programs or services do not imply
that they will be available in all countries in which their respective owner operates.

Any company, product, or services names may be trademarks or services marks of others.

All libraries used in this code are copyright their respective authors.

This code is based on the Microtar lightweight tar lirary written by rxi and the Elf-DOS code libraries written by Tony Hefner.

Microtar Lightweight Tar Library<br/>
Copyright (c) 2017 rxi

Elf-DOS Operating System<br/>
Copyright (c) 2026 by Tony Hefner.

ELFC 1802 C Compiler<br/>
Copyright (c) 2026 by Gaston Williams

The Pico/Elf Microcomputer Hardware<br/>
Copyright (c) 2020-2026 by Mike Riley

The 1802-Mini Microcomputer Hardware<br/>
Copyright (c) 2020-2026 by David Madole.

SBC1802 Cosmac MicroSystem Hardware<br/>
Copyright (C) 2021-2026 by Spare Time Gizmos.

AVI ELF II Rev D Microcomputer Hardware<br/>
Copyright 2022-2026 by Josh Bensadon, Andrew Wassan, et al.

Many thanks to the original authors for making their designs and code available as open source.

This code, firmware, and software is released under the [MIT License](http://opensource.org/licenses/MIT).

The MIT License (MIT)

Copyright (c) 2026 by Gaston Williams

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

**THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.**
