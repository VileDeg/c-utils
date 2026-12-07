#ifndef STRINGT_H
#define STRINGT_H

#include <stddef.h>
#include <string.h>
#include <common/error_handling.h>

#define STRING_GROWTH_FACTOR 2
#define STRING_MAX_CAPACITY  32768 // 32 KiB

#define STRING_ERROR_LEVEL 1
#define STRING_ENOCAP      ERROR_MAKE(1, STRING_ERROR_LEVEL)
#define STRING_ENOZERO     ERROR_MAKE(2, STRING_ERROR_LEVEL)

#define STRING_INIT_SIZE 4
#define STRING_INIT_CAP  (STRING_INIT_SIZE - 1)

typedef struct {
    char*  data;
    size_t size;     // bytes stored (excludes trailing '\0')
    size_t capacity; // space allocated (excludes trailing '\0')
} String;

/* Creation (stack / value) */
String string_create(void);
String string_create_cstr(const char* src, size_t len);
String string_create_cstr_nt(const char* src);
String string_create_move(String* src);

/* Creation (heap-allocated) */
String* string_create_alc(void);
String* string_create_alc_cstr(const char* src, size_t len);
String* string_create_alc_cstr_nt(const char* src);

/* Destruction & ownership */
void string_destroy(String* str);
void string_destroy_alc(String* str);
void string_move(String* dest, String* src);

/* Appending */
int string_append_cstr(String* dest, const char* src, size_t len);
int string_append_cstr_nt(String* dest, const char* src);
int string_append_char(String* dest, char c);

static inline int string_append_str(String* dest, const String* src) {
    return string_append_cstr(dest, src->data, src->size);
}

/* Search */
char* string_find_delim_cstr_nt(const char* src, const char* delim);
char* string_rfind_delim_cstr_nt(const char* src, const char* delim);

static inline char* string_find(String str, int val) {
    return strchr(str.data, val);
}

static inline char* string_rfind(String str, int val) {
    return strrchr(str.data, val);
}

static inline char* string_find_delim(String str, const char* delim) {
    return string_find_delim_cstr_nt(str.data, delim);
}

static inline char* string_rfind_delim(String str, const char* delim) {
    return string_rfind_delim_cstr_nt(str.data, delim);
}

/* Splitting */
int string_split_cstr(const char* src, size_t len, String* left, String* right, const char* delim);
int string_rsplit_cstr(const char* src, size_t len, String* left, String* right, const char* delim);
int string_split_cstr_nt(const char* src, String* left, String* right, const char* delim);
int string_rsplit_cstr_nt(const char* src, String* left, String* right, const char* delim);
int string_split(String src, String* left, String* right, const char* delim);
int string_rsplit(String src, String* left, String* right, const char* delim);

#endif // STRINGT_H