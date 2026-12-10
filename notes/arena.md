# Arena

The `mem_arena` is a standard linear allocator. It is initialised with `mem_arena_init()`, then allocate with the usual
`mem_arena_alloc`, `mem_arena_realloc`, and `mem_arena_calloc`.

Internally it is currently a `list<mem_block>` (dynmic array) with `mem_block` being `array[blk_size]`.
The default block size is `4096` bytes; if an allocation is larger then it makes a larger block. Currently, it will resize
an empty block on such a block allocation, but for partially filled last blocks it makes a new one.
There is no attempt to reuse the previous block's space when a new block is made.

It also internally keeps track of the last offset and last allocation amount, which is for `realloc`. 
Realloc has what (I think) is typically `realloc` behaviour: if `NULL` then it just does `alloc`, while 
it tries to reuse the space if it was the last allocated space, else it makes a new allocation.