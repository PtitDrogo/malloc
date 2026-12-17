# We are recoding our own malloc, fun !

### How does the kernel gives me memory

mmap() is a very fun function that we will be using to allocate memory for our malloc. (we are not touching brk because we value human life)

Understanding even a little bit what mmap and does is a great place to start.
It's actually used for many things, just for malloc, but for our intent and purposes, this is it

![alt text](./pictures/image.png)

Some helpful Definition:

#### VMA

A contiguous region of a process's virtual address space

#### MMU:

A hardware component of the CPU responsible for translating virtual addresses into physical addresses.

Each process get its own Virtual Memory, if you know anything about assembly, everything is a memory address, so its really helpful
for programms to not have to be aware of where exactly they are in memory and just pretend they start at address 0.

#### Explanation of diagram

So the Kernel updates the VMA, when we call mmap for memory, the kernel will say :
"Well looking at the virtual memory of this process, space from 0 to 20 is available, lets give him that"
Then later if we ask again, it will see 0 to 20 is taken, and give us 20 to 40.
Thing is, these address are made up, its then the job of the mmu to find real physical space that correspond
to this virtual memory. It keeps a bookmark of that, called the Page table, to know what virtual memory correspond to what
physical piece of memory.
The very first time we use mmap and create a brand new virtual address, it wont be in the page table, so the mmu will have to
create a new entry in the page table and find actual memory !

This isn't terribly important for this project, but fun to know.

Now that we know that, what about mmap.

### mmap

```c
void *mmap(
    void *addr,
    size_t length,
    int prot,
    int flags,
    int fd,
    off_t offset
);
```

We use that with :

```c
    void *ptr = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
```

#### addr

Thats the starting address in the VIRTUAL(!) memory, NULL means we let mmap decide for us. You want to let mmap decide.

#### length

How much memory you want ! This will get rounded up to Page Size (usually 4096 bytes), we round it ourselves manually anyway for fun.
It is in fact so recommended to let mmap decide that even if you give an address, its treated as a subjection and mmap can reject it.

#### prot

What we can do with the memory. mmap can be used in many ways, such as sharing data between process (where you would want to only allow read). But here we want workable pieces of memory, so we allow read and write

#### flags

Various flags you can add, here MAP_ANONYMOUS means its not backed by a file, we just want a zeroed out page, MAP_PRIVATE ensure
our memory stays private to us, if any other processes touches it, they would just copy it to their own memory isnt of overwriting ours.

#### fd

This is where we would pass a file fd if we wanted to map one into memory, but we dont ! so -1 is a convention

#### offset

Another file related variable, where we would want the file to start in memory (if we wanted to write before the file we put in memory for meta data exemple, we would write some numbers of bytes here !);

And that's it for mmap ! It gives us some pages of memory, that we will then have to track ourselves. For that, we have a strategy.

## The Subject main strat

![alt text](./pictures/image-1.png)

The subject is ADAMANT about us creating 3 different type of `zones` for our allocation, each containing at least 100 `blocks` of memory (we have chosen 128 per zones because we love multiples of 2).

The size of each zone is made self evident by our helper function

```c
static t_zone_type get_alloc_type(size_t size) {
    int alloc_type;
    if (size <= 128) {
        alloc_type = TINY;
    } else if (size <= 4096) {
        alloc_type = SMALL;
    } else {
        alloc_type = LARGE;
    }
    return alloc_type;
}
```

Depending on which size malloc gets, we up it in a different sized zone. This is mainly done so we don't call mmap a ton of time, and try to make good use of our pages, as they are 4096 bytes big, trying to cram as much data as we can in there is just good business.

The initial implementation is then pretty easy, we get some memory, find out which block it should be in, and if a zone is has all of its blocks full, we create a new zone.

"Freeing" a Zone then becomes just going to a block and flipping a boolean. Then next time we look for a free block, we see the boolean is set not unused, so we write our data and flip the boolean again.

This is great and all, and would be enough if we did the mandatory part, but the very last subject asks us to implement "defragmentation", and as you will see, with this approach, its by Definition impossible !

### Defragmentation

In our current implementation, it doesnt matter how big our actual memory usage is, it will always takes the entire space of the block, even if
we do two malloc of 10 back to back, each will take 128 bytes of memory in their own block, even tho they could nicely sit next to one another.

Defragmentation is a problem then better described assuming we dont make these huge blocks

![alt text](./pictures/image-2.png)

If you do not combine the blocks, a malloc of 200 will completely skip the 200 available space on disk, purely because it was artificially
divided in two blocks.

We've implemented a simple defragmentation process, where we coalesce the blocks of a zone together after each free !

```c
static void coalesce(t_zone_hdr *zone) {
    t_block_hdr *block = (t_block_hdr *)(zone + 1);

    while (block) {
        t_block_hdr *next_b = next_block(zone, block);
        if (next_b && !block->used && !next_b->used) {
            block->size += sizeof(t_block_hdr) + next_b->size;
            paint(next_b, sizeof(t_block_hdr), SCRIBBLE_FREE);
        } else
            block = next_b;
    }
}
```

(rant: It is not as efficient as glibc because we iterate through all the blocks instead of just checking the neighbors, but it was done this way because I don't trust the 42 tests, and have implemented an overly safe version of free that doesnt crash on errors.)

This way, our zones can actually contain many many more allocations than 128 ! Except the LARGE one of course, this one only gets one allocation because its bigger than pages !

# How to use

## To compile

Just run

```bash
make
```

and you will compile the .so file.
If you run

```bash
make test
```

You will compile a `test` binary that you can just run as is, and it will execute whatever test file I decided to keep in the makefile.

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

## Bonuses

There's some flags and additionnal debugging functions

### Flags

| Flag                          | Description                                         |
| ----------------------------- | --------------------------------------------------- |
| `FT_MALLOC_VERBOSE`           | Prints each allocation call as it happens.          |
| `FT_MALLOC_SHOW_AT_EXIT`      | Shows memory still allocated on exit.               |
| `FT_MALLOC_SCRIBBLE`          | Fills allocated and freed memory with marker bytes. |
| `FT_MALLOC_CHECK_UAF`         | Detects writes to freed memory.                     |
| `FT_MALLOC_CANARY`            | Detects small buffer overflows.                     |
| `FT_MALLOC_CHECK_DOUBLE_FREE` | Detects double or invalid frees.                    |
| `FT_MALLOC_FAIL_AT=N`         | Makes the Nth allocation fail.                      |

## Functions

| Function              | Description                                                  |
| --------------------- | ------------------------------------------------------------ |
| `show_alloc_mem()`    | Lists current allocations                                    |
| `show_alloc_mem_ex()` | Shows the history of function calls.                         |
| `show_hex_dump(ptr)`  | Hex dumps memory from `ptr` onward, or everything if `NULL`. |

# Conclusion

I've had fun coding Malloc and I learned a bunch, and theres many little things I haven't mentionned that were fun to do and reminded me on my work in cyber security on rainfall/override. If you wanna chat about allocating strategies or security strategies, hit me up ! Ive only scratched the surface

![alt text](./pictures/image-3.png)

![alt text](./pictures/image-4.png)
