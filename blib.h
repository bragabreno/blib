// This library is similar in structure to Sean Barrett's stb_*,
// meaning that it aims to provide basic, yet useful, utilities 
// to C programs in a single (header) file. Its aforementioned trait, 
// as well as the fact that it tries to be (even if incrementally)
// as independent as possible from external libraries, makes so that
// blib can be easily embedded in the applications that may need 
// its provided functionalities.
//
// Additionally, this library experiments with the newest features
// added to the ISO C Standard as well as with GNU C and Clang extensions.
// Therefore, "universal" portability, something very frequently associated 
// with C, is deliberately not one of its goals. Most mainstream
// platforms are supported by these two compilers, though.
//
// By and large, these experiments tinker with C's translation time
// capabilities, something that can still only be achieved with a 
// decent amount of preprocessor use. So, by doing as the Romans do,
// there will be many macro tricks, albeit in ways that are as useful 
// (e.g., when they improve type safety or ergonomics) and transparent as possible.

#ifndef blib_h
#define blib_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stddef.h>
#include <stdint.h>
#include <assert.h>

typedef unsigned char uchar;
typedef struct { size_t typed; } ucount;
typedef size_t usize;
typedef uintptr_t uptr;

#define blib_token_concat_aux(a, b) a##b
#define blib_token_concat3_aux(a, b, c) a##b##c
#define blib_token_concat4_aux(a, b, c, d) a##b##c##d
#define blib_token_concat(a, b) blib_token_concat_aux(a, b)
#define blib_token_concat3(a, b, c) blib_token_concat3_aux(a, b, c)
#define blib_token_concat4(a, b, c, d) blib_token_concat4_aux(a, b, c, d)

#define blib_token_str_aux(value) #value
#define blib_token_str(value) blib_token_str_aux(value)

#define countof(arr) (sizeof(arr) / sizeof((arr)[0]))

#define blib_const_cast(ptr) ((typeof_unqual(*(ptr)) *)(ptr))


#define blib_is_array(arg) _Generic(typeof(arg), typeof((arg)[0])[]: 1, default: 0)
#define blib_req_is_array(arg) static_assert(blib_is_array(arg), "Unfulfilled requirement: " blib_token_str(arg) " is expected to have an array type.")

#define blib_eql_types(arg_1, arg_2) _Generic(typeof_unqual(arg_1), typeof_unqual(arg_2): 1, default: 0)
#define blib_typesqual_eql(arg_1, arg_2) _Generic(typeof(arg_1), typeof(arg_2): 1, default: 0)
#define blib_req_eql_types(arg, type) static_assert(blib_eql_types(arg, type), "Unfulfilled requirement: " blib_token_str(arg) "'s type is expected to be the same as " blib_token_str(type) "'s. ")

#define blib_eql_sizes(arg_1, arg_2) (sizeof(arg_1) == sizeof(arg_2))
#define blib_req_eql_sizes(arg_1, arg_2) static_assert(blib_eql_sizes(arg_1, arg_2), "Unfulfilled requirement: " blib_token_str(arg_1) "'s size is expected to be the same as " blib_token_str(arg_2) "'s.")


#define blib_scoped_enum_define(name, underlying_type, ...)             \
typedef underlying_type name;                                           \
typedef struct { name __VA_ARGS__; } blib_token_concat(name, _entries); \
constexpr blib_token_concat(name, _entries) blib_token_concat(name, s)


blib_scoped_enum_define(blib_statuscode, uchar, ok, out_of_memory, overflow, out_of_bounds, unknown) =
{
    .ok = 0,
    .out_of_memory = 1,
    .overflow = 2,
    .out_of_bounds = 3,

    .unknown = 4,
};
static_assert(blib_statuscodes.ok == 0, "A success status code value is assumed to be 0.");

static char const *
blib_statuscode_string(blib_statuscode c)
{
    #define return_str_for_(c) blib_statuscodes.c: return blib_token_str(c)
    switch (c)
    {
        case return_str_for_(ok);
        case return_str_for_(out_of_memory);
        case return_str_for_(overflow);
        case return_str_for_(out_of_bounds);

        default:
        case return_str_for_(unknown);
    }
}


#define blib_dbg_tofmtspec(arg) \
_Generic(                       \
    typeof(arg),                \
    int: "%d",                  \
    bool: "%d",                 \
    char: "%c",                 \
    usize: "%zu",               \
    float: "%f",                \
    double: "%f",               \
    char *: "%s",               \
    void *: "%p",               \
                                \
    default: "?"                \
)

#define blib_dbg_inspect(arg)                       \
({                                                  \
    char argname[] = blib_token_str(arg);           \
    auto obj = (arg);                               \
                                                    \
    fprintf(stderr, "%s = ", argname);              \
    fprintf(stderr, blib_dbg_tofmtspec(obj), obj);  \
    fprintf(stderr, ";\n");                         \
})


struct blib_mem
{
    usize count;
    uchar *addr;
};

#define blib_mem(type)                              \
{                                                   \
    ucount count;                                   \
    blib_req_eql_sizes(typeof(type) *, uchar *);    \
    typeof(type) *addr;                             \
}

struct blib_mem_request
{
    struct blib_mem *mem;
    usize const count;
    usize const align;
};

struct blib_mem_allocator;
struct blib_mem_ops
{
    blib_statuscode (*alloc)(
    	struct blib_mem_allocator *base,
        struct blib_mem_request *request
    );

    void (*dealloc)(
        struct blib_mem_allocator *base,
        struct blib_mem_request *request
    );

    blib_statuscode (*realloc)(
        struct blib_mem_allocator *base,
        struct blib_mem_request *request
    );
};

struct blib_mem_allocator
{
    struct blib_mem_ops const *ops;
};

#define assert_allocator_nonnull_(a)                        \
({                                                          \
    blib_req_eql_types(a, struct blib_mem_allocator *);     \
                                                            \
    assert(a != nullptr);                                   \
    assert(a->ops != nullptr);                              \
    assert(a->ops->alloc != nullptr);                       \
})

#define assert_request_nonnull_(r)                          \
({                                                          \
    blib_req_eql_types(r, struct blib_mem_request *);       \
                                                            \
    assert(r != nullptr);                                   \
    assert(r->mem != nullptr);                              \
    assert(r->count != 0);                                  \
})

#define blib_mem_alloc(allocator_arg, type_arg, mem_arg)                        \
({                                                                              \
    __label__ on_err_;                                                          \
    struct blib_mem_allocator *allocator_ = (allocator_arg);                    \
    assert_allocator_nonnull_(allocator_);                                      \
                                                                                \
    blib_req_is_array((type_arg){});                                            \
    typedef typeof((type_arg){}[0]) elm_type_;                                  \
                                                                                \
    auto mem_ = (mem_arg);                                                      \
    blib_req_eql_types(mem_->addr, elm_type_ *);                                \
    blib_req_eql_types(mem_->count, ucount);                                    \
    assert(mem_ != nullptr);                                                    \
                                                                                \
    blib_statuscode ret = blib_statuscodes.ok;                                  \
                                                                                \
    if (mem_->count.typed > SIZE_MAX / sizeof(elm_type_))                       \
    {                                                                           \
        ret = blib_statuscodes.overflow;                                        \
        goto on_err_;                                                           \
    }                                                                           \
    usize const mem_bytes_ = mem_->count.typed * sizeof(elm_type_);             \
                                                                                \
    ucount const alloc_count_ = { countof((type_arg) {}) };                     \
    if (alloc_count_.typed > SIZE_MAX / sizeof(elm_type_))                      \
    {                                                                           \
        ret = blib_statuscodes.overflow;                                        \
        goto on_err_;                                                           \
    }                                                                           \
    usize alloc_bytes_ = alloc_count_.typed * sizeof(elm_type_);                \
                                                                                \
    struct blib_mem untyped_ = {                                                \
        .addr = (uchar *) mem_->addr,                                           \
        .count = mem_bytes_                                                     \
    };                                                                          \
                                                                                \
    ret = allocator_->ops->alloc(                                               \
        allocator_,                                                             \
        &(struct blib_mem_request) {                                            \
            .mem = &untyped_,                                                   \
            .count = alloc_bytes_,                                              \
            .align = alignof(elm_type_)                                         \
        }                                                                       \
    );                                                                          \
                                                                                \
    if (ret == blib_statuscodes.ok)                                             \
    {                                                                           \
        mem_->addr = (elm_type_ *) untyped_.addr;                               \
        mem_->count.typed = untyped_.count / sizeof(elm_type_);                 \
    }                                                                           \
                                                                                \
    on_err_:                                                                    \
        ret;                                                                    \
})


static usize
blib_mem_getadjust(usize align, uptr addr)
{
    blib_req_eql_sizes(uptr, usize);
    assert(
        align != 0 && (align & (align - 1)) == 0 &&
        "Alignment must be a power of two."
    );

    usize adjust = (usize)(-addr) & (align - 1);

    return adjust;
}

struct blib_mem_arena
{
    struct blib_mem_allocator base;
    struct { usize beg, end; } last_block;
    struct { usize allocd; uchar *addr; } buf;
};




#define blib_mem_arena_init(arg_arena, arg_buf)                     \
({                                                                  \
    struct blib_mem_arena *arena_ = (arg_arena);                    \
    assert(arena_ != nullptr);                                      \
    auto buf_ = (arg_buf);                                          \
    assert(buf_ != nullptr);                                        \
    blib_req_is_array(*buf_);                                       \
                                                                    \
    *arena_ = (struct blib_mem_arena ){                             \
        .base = &blib_mem_arena_ops,                                \
        .last_block = { .beg = 0, .end = 0 },                       \
        .buf = { .allocd = sizeof(*buf_), .addr = (uchar *) buf_}   \
    };                                                              \
})

static blib_statuscode
blib_mem_arena_realloc(
    struct blib_mem_allocator *base,
    struct blib_mem_request *request
)
{
    blib_req_eql_sizes(uptr, usize);
    assert_allocator_nonnull_(base);
    assert_request_nonnull_(request);

    if (request->mem->count == 0) assert(request->mem->addr == nullptr);
    if (request->mem->addr == nullptr) assert(request->mem->count == 0);

    auto arena = (struct blib_mem_arena *) base;
    if (arena->buf.allocd == 0) assert(arena->buf.addr == nullptr);
    if (arena->buf.addr == nullptr) assert(arena->buf.allocd == 0);
    assert((uptr) arena->buf.addr <= UINTPTR_MAX - arena->buf.allocd);
    assert(arena->buf.allocd >= arena->last_block.end);
    assert(arena->last_block.end >= arena->last_block.beg);

    blib_statuscode ret = blib_statuscodes.ok;
    if (request->count > arena->buf.allocd) return blib_statuscodes.out_of_memory;

    struct blib_mem old = *request->mem;
    uchar  *lbb_addr = arena->buf.addr + arena->last_block.beg;
    uchar *lbe_addr = arena->buf.addr + arena->last_block.end;

    bool const in_place = (uptr) lbb_addr == (uptr) old.addr;
    uchar *alloc = in_place? lbb_addr : lbe_addr;

    usize const avail = arena->buf.allocd - arena->last_block.end;
    usize const adjust = blib_mem_getadjust(request->align, (uptr) alloc);
    if (request->count + adjust > avail) return blib_statuscodes.out_of_memory;
    alloc += adjust;

    bool const shrink = request->count < old.count;
    if (!in_place)
    {
        usize const count = shrink? request->count : old.count;
        memcpy(alloc, old.addr, count);
        arena->last_block.beg = arena->last_block.end + adjust;
    }

    arena->last_block.end = arena->last_block.beg + request->count;

    request->mem->addr = alloc;
    request->mem->count = request->count;

    return blib_statuscodes.ok;
}

static void
blib_mem_arena_dealloc(
    struct blib_mem_allocator *,
    struct blib_mem_request *
)
{
    return;
}


static const struct blib_mem_ops blib_mem_arena_ops = 
{
    .alloc = blib_mem_arena_realloc,
    .realloc = blib_mem_arena_realloc,
    // .dealloc = blib_mem_arena_dealloc,
};

#endif /* blib_h */
