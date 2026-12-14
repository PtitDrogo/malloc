# We are recoding our own malloc, fun !

ZONES:

```
TINY: 1-128
SMALL: 128-1024
LARGE 1024+
```

```
Flags	                         Result
MAP_PRIVATE + file	             Read file contents, edits stay local to your process
MAP_SHARED + file	             Read file contents, edits go back to the file
MAP_PRIVATE | MAP_ANONYMOUS	     Private zeroed memory (what malloc uses for large allocations)
MAP_SHARED | MAP_ANONYMOUS	     Zeroed memory shared with child processes after fork()
```

Cool Idea to get a 16 bytes size header.

```
to save space later, pack free into the low bit of size (the low 4 bits are always zero after rounding).
```

![alt text](image.png)


## The two `.so` files

- `libft_malloc_$HOSTTYPE.so` (e.g. `libft_malloc_x86_64_Linux.so`): the actual compiled library. Its name includes the architecture and OS.
- `libft_malloc.so`: a symbolic link to the file above, giving a stable name to link or preload on any machine.

## Running a program with ft_malloc

`run-with-ft_malloc.sh` contains:

```sh
#!/bin/sh
LD_PRELOAD="$PWD/libft_malloc.so" "$@"
```

Build, then run any command through it from the project root:

```sh
make
chmod +x run-with-ft_malloc.sh
./run-with-ft_malloc.sh ls -la
```

### What it does

- `#!/bin/sh`: runs the script with `sh`.
- `LD_PRELOAD=...`: sets the variable for that one command only
- `"$PWD/libft_malloc.so"`: full path to the library in the current directory.
- `"$@"`: the command and arguments you passed, with their quoting preserved.

### Why it works

Most programs are dynamically linked: functions like `malloc` are looked up in shared libraries at runtime. `LD_PRELOAD` tells the dynamic linker to load our library before the others, including libc. The first `malloc` found wins, so the program uses ours without being recompiled.

This applies to the functions our library exports. It has no effect on statically linked programs, and is restricted for setuid programs such as `sudo`.