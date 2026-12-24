#ifndef JR_UTILS_H
#define JR_UTILS_H


#include <ctype.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef size_t usz;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef float f32;
typedef double f64;


#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
    #define DEFAULT_CAP 64
    #define nullptr NULL
    #include <stdbool.h>
#else
    constexpr usz DEFAULT_CAP = 64;
#endif

#if defined(__WIN32)
    #include <windows.h>

    #define OS_ALLOC(size) VirtualAlloc(nullptr, \
            size,                                \
            MEM_COMMIT | MEM_RESERVE,            \
            PAGE_READWRITE)
    
    #define OS_RESERVE(size) VirtualAlloc(nullptr, \
        size,                                      \
        MEM_RESERVE,                               \
        PAGE_NOACCESS)
    #define OS_FREE(data) VirtualFree((data), 0, MEM_RELEASE)
    #define OS_ALLOC_FAILED nullptr
                                                         
    static usz get_page_size(void) { 
        SYSTEM_INFO si;                                  
        GetSystemInfo(&si);                              
        return (usz) si.dwAllocationGranularity;         
    }                                                    

#else 
    
    #include <sys/mman.h>
    #include <unistd.h>
    #define OS_ALLOC(size) mmap(nullptr, \
            size,                        \
            PROT_READ | PROT_WRITE,      \
            MAP_PRIVATE | MAP_ANONYMOUS, \
            -1,                          \
            0)
    
    #define OS_RESERVE(size) mmap(nullptr,   \
            size, PROT_NONE, MAP_PRIVATE     \
            | MAP_ANONYMOUS | MAP_NORESERVE, \
            -1, 0)
    #define OS_FREE(data, size) munmap((data), (size))
    #define OS_ALLOC_FAILED MAP_FAILED

    static usz get_page_size(void) {
        u64 size = sysconf(_SC_PAGESIZE);
        return size > 0 ? (usz) size : 0;
    }
#endif

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

#define KiB(amount) ((usz)(amount) << 10)
#define MiB(amount) (KiB(amount) << 10)
#define GiB(amount) (MiB(amount) << 10)


#define UNUSED(x) ((void)(x))
#define I_SWEAR_I_DO_NOTHING_I_AM_USELESS
#define ALIGNMENT sizeof(void *) * 2


#define SV_FORMATTED  %.*s
#define SV_FORMAT(jr_string_view) (jr_string_view).size, (char *)(jr_string_view).data

#define ERROR_NCONDITION(message, action)                                                \
    do {                                                                                 \
        fprintf(stderr, "Error: %s {\n\tFile -> %s\n\tLine -> %d\n\tFunction -> %s\n}\n", \
                message, __FILE__, __LINE__, __func__);                                  \
            action;                                                                      \
} while (0)                                                                              \

#define ERROR_CHECK(condition, message, action)                                              \
    do {                                                                                     \
        if (condition) {                                                                     \
            fprintf(stderr, "Error: %s {\n\tFile -> %s\n\tLine -> %d\n\tFunction -> %s\n}\n", \
                        message, __FILE__, __LINE__, __func__);                              \
            action;                                                                          \
        }                                                                                    \
    } while (0)                                                                              \


#define WARNING_CHECK(condition, message, action)                                              \
    do {                                                                                       \
        if (condition) {                                                                       \
            fprintf(stderr, "Warning: %s {\n\tFile -> %s\n\tLine ->%d\n\tFunction -> %s\n}\n", \
                    message, __FILE__, __LINE__, __func__);                                    \
            action;                                                                            \
        }                                                                                      \
                                                                                               \
    } while (0)                                                                                \

#define WARN(message, action)                                                              \
    do {                                                                                   \
        fprintf(stderr, "Warning: %s {\n\tFile -> %s\n\tLine ->%d\n\tFunction -> %s\n}\n", \
                    message, __FILE__, __LINE__, __func__);                                \
            action;                                                                        \
   } while (0)

#define make_allocator(T, capacity)               \
    (jr_allocator) {                              \
        .internal_allocator = make_##T(capacity), \
        .allocate = T##_allocate,                 \
        .destroy = T##_destroy,                   \
        .reset = T##_reset                        \
    }                                             \




typedef struct {
    u8* data;
    usz offset;
    usz capacity;
    usz page_size;
    usz pages_allocated;
} jr_dyarena;

jr_dyarena* make_dyarena(usz capacity);
void* dyarena_allocate(void* arena, usz size);
void dyarena_destroy(void* arena);
void dyarena_reset(void* arena);


typedef struct {
    u8* data;
    usz offset;
    usz capacity;
} jr_arena;

jr_arena* make_arena(usz capacity);
void* arena_allocate(void* arena, usz size);
void arena_destroy(void* arena);
void arena_reset(void* arena);

typedef struct {
    void* internal_allocator;

    void*(*allocate)(void* internal_allocator, usz size);
    void(*destroy)(void* internal_allocator);
    void(*reset)(void* internal_allocator);
} jr_allocator;

void* lame_alloc(void* useless, usz size);
void lame_destroy(void* data);
void lame_reset(void* useless);

#define make_lame_allocator() (jr_allocator) { \
    .internal_allocator = nullptr,             \
    .allocate = lame_alloc,                    \
    .destroy = lame_destroy,                   \
    .reset = lame_reset                        \
}


typedef struct {
    void* instance;
    void*(*get)(void* instance);
} jr_collection;




#define SV_LITERAL(s) (jr_string_view) { \
    .data = (const u8*)(s),              \
    .size = sizeof(s) - 1                \
}                                        \


typedef struct {
    const u8* data;
    usz size;
} jr_string_view;


jr_string_view to_sv(const char* cstring);
char* to_cstring(jr_string_view* sv, jr_allocator* allocator);
void sv_chop_left(jr_string_view* sv);
void sv_chop_right(jr_string_view* sv);
void sv_trim(jr_string_view* sv);
bool sv_equals(jr_string_view sv1, jr_string_view sv2);
jr_string_view sv_substring(jr_string_view og, usz init_index, usz fin_index);

typedef struct {
    void* instance;

    usz(*get_size)(void* instance);
    void(*append)(void* instance, void* element);
    void*(*get)(void* instance, usz index);
    void(*destroy)(void* instance);
} jr_list;

#define make_list(kind, NAME, capacity)                 \
    (jr_list) {                                         \
            .instance = make_##NAME##_##kind(capacity), \
            .get_size = NAME##_##kind##_size,           \
            .append = NAME##_##kind##_append,           \
            .get = NAME##_##kind##_get,                 \
            .destroy = NAME##_##kind##_destroy          \
        }                                               \

#define GEN_ARRAYLIST_OF(T, NAME)                                                      \
    typedef struct {                                                                   \
        T* data;                                                                       \
        usz size;                                                                      \
        usz capacity;                                                                  \
    } NAME##_arraylist;                                                                \
                                                                                       \
    static inline NAME##_arraylist* make_##NAME##_arraylist(usz capacity) {            \
        NAME##_arraylist* out =                                                        \
            (NAME##_arraylist*)malloc(sizeof(NAME##_arraylist));                       \
                                                                                       \
        ERROR_CHECK(SIZE_MAX / sizeof(T) < capacity,                                   \
                    "List too large", exit(EXIT_FAILURE));                             \
        void* temp = malloc(sizeof(T) * capacity);                                     \
        ERROR_CHECK(temp == nullptr,                                                   \
                "Could not allocate memory for new list", exit(EXIT_FAILURE));         \
        out->data = temp;                                                              \
        out->capacity = capacity;                                                      \
        out->size = 0;                                                                 \
        return out;                                                                    \
    }                                                                                  \
                                                                                       \
    static inline usz NAME##_arraylist_size(void* list) {                              \
        return ((NAME##_arraylist*)list)->size;                                        \
    }                                                                                  \
                                                                                       \
    static inline void NAME##_arraylist_append(void* list, void* element) {            \
        NAME##_arraylist* actual_list = (NAME##_arraylist *) list;                     \
        if (actual_list->size == actual_list->capacity) {                              \
            usz resized_capacity = actual_list->capacity * 2;                          \
            ERROR_CHECK(SIZE_MAX / sizeof(T) < resized_capacity,                       \
                    "List too large", exit(EXIT_FAILURE));                             \
            void* temp = realloc(actual_list->data, resized_capacity * sizeof(T));     \
            ERROR_CHECK(temp == nullptr, "Could not resize list", exit(EXIT_FAILURE)); \
                                                                                       \
            actual_list->data = temp;                                                  \
            actual_list->capacity *= 2;                                                \
        }                                                                              \
        actual_list->data[actual_list->size++] = *(T*)element;                         \
    }                                                                                  \
                                                                                       \
    static inline void* NAME##_arraylist_get(void* list, usz index) {                  \
        NAME##_arraylist* actual_list = (NAME##_arraylist *) list;                     \
        ERROR_CHECK(index >= actual_list->size,                                        \
                    "Accessing invalid index of list", exit(EXIT_FAILURE));            \
        return &actual_list->data[index];                                              \
    }                                                                                  \
                                                                                       \
    static inline void NAME##_arraylist_destroy(void* list) {                          \
        NAME##_arraylist* actual_list = (NAME##_arraylist*)list;                       \
        free(actual_list->data);                                                       \
        actual_list->size = 0;                                                         \
        actual_list->capacity = 0;                                                     \
        free(actual_list);                                                             \
    }                                                                                  


//functional stuff
typedef bool(*predicate_bare)(void* element);
typedef void(*consumer_bare)(void* element);
typedef void*(*function_bare)(void* element);
typedef void*(*supplier_bare)(void);


typedef bool(*bipredicate_bare)(void* element1, void* element2);
typedef void(*biconsumer_bare)(void* element1, void* element2);
typedef void*(*bifunction_bare)(void* element1, void* element2);


typedef enum { BI, SINGLE } functional_tag;

typedef struct {
    functional_tag tag;
    union {
        predicate_bare predicate;
        bipredicate_bare bipredicate;
    };
} jr_predicate;

typedef struct {
    functional_tag tag;
    union {
        consumer_bare consumer;
        bipredicate_bare biconsumer;
    };
} jr_consumer;

typedef struct {
    functional_tag tag;
    union {
        function_bare function;
        bifunction_bare bifunction;
    };
} jr_function;

typedef struct {
    supplier_bare supplier;
} jr_supplier;


void for_each_single(jr_list* list, jr_consumer consumer); 
void for_each_bi(jr_list* list, void* secondary, jr_consumer consumer);
bool any_match_single(jr_list* list, jr_predicate predicate);
bool any_match_bi(jr_list* list, void* secondary, jr_predicate predicate);
bool all_match_single(jr_list* list, jr_predicate predicate);
bool all_match_bi(jr_list* list, void* secondary, jr_predicate predicate);





#ifdef __BLOCKS__
    typedef void(^jr_block_consumer)(...);
    typedef void*(^jr_block_function)(...);
    typedef bool(^jr_block_predicate)(...);
#endif



typedef struct {
    void* instance;

    void(*push)(void* instance, void* element);
    void*(*peek)(void* instance);
    void*(*pop)(void* instance);
    bool(*is_empty)(void* instance);
} jr_stack;


#define GEN_FSTACK_OF(T, NAME)                                                                    \
    typedef struct {                                                                              \
        T* data;                                                                                  \
        usz pos;                                                                                  \
        usz capacity;                                                                             \
    } NAME##_fstack;                                                                              \
                                                                                                  \
    NAME##_fstack make_##NAME##_fstack(usz init_capacity) {                                       \
        void* temp = malloc(sizeof(T) * init_capacity);                                           \
        ERROR_CHECK(temp == nullptr, "Could not alloc memory", exit(EXIT_FAILURE));               \
        return (NAME##_fstack) {                                                                  \
            .data = (T *) temp,                                                                   \
            .pos = 0,                                                                             \
            .capacity = init_capacity                                                             \
        };                                                                                        \
    }                                                                                             \
    static inline void NAME##_fstack_push(void* instance, void* element) {                        \
        NAME##_fstack* stack = (NAME##_fstack *) instance;                                        \
        T casted_element = *(T *) element;                                                        \
        WARNING_CHECK(stack->pos == stack->capacity, "Cannot push to stack, stack full", return); \
        stack->data[stack->pos++] = casted_element;                                               \
                                                                                                  \
    }                                                                                             \
                                                                                                  \
    static inline void* NAME##_fstack_peek(void* instance) {                                      \
        NAME##_fstack* stack = (NAME##_fstack *) instance;                                        \
        WARNING_CHECK(stack->pos == 0, "Cannot peek, stack is empty", return nullptr);            \
        return &stack->data[stack->pos];                                                          \
    }                                                                                             \
                                                                                                  \
    static inline void* NAME##_fstack_pop(void* instance) {                                       \
        NAME##_fstack* stack = (NAME##_fstack *) instance;                                        \
        WARNING_CHECK(stack->pos == 0, "Cannot peek, stack is empty", return nullptr);            \
        return &stack->data[stack->pos--];                                                        \
    }                                                                                             \
                                                                                                  \
    static inline bool NAME##_fstack_is_empty(void* instance) {                                   \
        return ((NAME##_fstack *) instance)->pos == 0;                                            \
    }

#define GEN_RSTACK_OF(T, NAME)                                                                \
    typedef struct {                                                                          \
        T* data;                                                                              \
        usz pos;                                                                              \
        usz capacity;                                                                         \
    } NAME##_rstack;                                                                          \
                                                                                              \
                                                                                              \
    static inline NAME##_rstack* make_##NAME##_rstack(usz init_capacity) {                    \
        void* temp = malloc(sizeof(T) * init_capacity);                                       \
        ERROR_CHECK(temp == nullptr, "Could not allocate memory", exit(EXIT_FAILURE));        \
        return (NAME##_rstack) {                                                              \
            .data = (T *) temp,                                                               \
            .pos = 0,                                                                         \
            .capacity = init_capacity                                                         \
        };                                                                                    \
    }                                                                                         \
                                                                                              \
    static inline void NAME##_rstack_push(void* instance, void* element) {                    \
        NAME##_rstack* stack = (NAME##_rstack *) instance;                                    \
        T casted_element = *(T *) element;                                                    \
        if (stack->pos == stack->capacity) {                                                  \
            void* temp = realloc(stack->data, sizeof(T) * stack->capacity * 2);               \
            ERROR_CHECK(temp == nullptr, "Could not realloc for rstack", exit(EXIT_FAILURE)); \
            stack->data = temp;                                                               \
            stack->capacity *= 2;                                                             \
        }                                                                                     \
        stack->data[stack->pos++] = casted_element;                                           \
                                                                                              \
    }                                                                                         \
                                                                                              \
    static inline void* NAME##_rstack_peek(void* instance) {                                  \
        NAME##_rstack* stack = (NAME##_rstack *) instance;                                    \
        WARNING_CHECK(stack->pos == 0, "Cannot peek, stack is empty", return nullptr;);       \
        return &stack->data[stack->pos];                                                      \
    }                                                                                         \
                                                                                              \
    static inline void* NAME##_rstack_pop(void* instance) {                                   \
        NAME##_rstack* stack = (NAME##_rstack *) instance;                                    \
        WARNING_CHECK(stack->pos == 0, "Cannot peek, stack is empty", return nullptr;);       \
        return &stack->data[stack->pos--];                                                    \
    }                                                                                         \
                                                                                              \
    static inline bool NAME##_rstack_is_empty(void* instance) {                               \
        return ((NAME##_rstack *) instance)->pos == 0;                                        \
    }                                                                                         \
                                                                                              \
                                                                                              
#define make_stack(kind, NAME, capacity)                                                      \
    (jr_stack) {                                                                              \
        .instance =  make_##NAME##_##kind(capacity),                                          \
        .push = NAME##_##kind##_push,                                                         \
        .pop = NAME##_##kind##_pop,                                                           \
        .peek = NAME##_##kind##_peek,                                                         \
        .is_empty = NAME##_##kind##_is_empty                                                  \
}                                                                                             \


//                                                                 \
// #define GEN_OPTIONAL_OF(T, NAME)                                \
//     typedef struct {                                            \
//         T* value;                                               \
//         bool has_value;                                         \
//     } NAME##_optional;                                          \
//                                                                 \
//     static inline void NAME##_if_exists_do(NAME##_optional* op, \
//                           jr_consumer consumer) {}              \
//                                                                 \
//     static inline T NAME##_get_if_exists(NAME##_optional* op) { \
//         if (op->has_value) return op->value;                    \
//     }                                                           \
//                                                                 \
//     static inline void NAME##_handle_empty(){}                  \
//


typedef struct {
    void* instance;

    void*(*get)(void* instance);
    void(*add)(void* instance);
    usz(*size)(void* instance);
} jr_set;



//
// #define GEN_PAIR_OF(NAME, KT, VT) \
//     typedef struct { KT key; VT value; } NAME##_pair;
//
// typedef struct { void* instance; } jr_pair;
//
// #define GEN_HASHMAP_OF(MAP_NAME, PAIR_NAME, KT, VT) \
//     GEN_PAIR_OF(PAIR_NAME, KT, VT);                 \
//     typedef struct {                                \
//         jr_pair* kv_pair;                            \
//         usz size;                                   \
//     } MAP_NAME##_hm;                                \
//
// typedef struct {
//     void* instance;
//
//     void*(*get)(void* instance);
//     void(*add)(void* instance);
//     usz(*size)(void* instance);   
// } jr_map;
//
//
usz hash_sv(jr_string_view sv);
u64 hash_64(u64 value);

#define hash(value) _Generic((value), \
    jr_string_view: hash_sv,          \
    u64: hash_64                      \
                                      \
)(value)

#endif
