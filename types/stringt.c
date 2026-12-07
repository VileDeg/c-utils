#include <types/stringt.h>

#include <stdlib.h>
#include <common/defines.h>
#include <common/stdlib_overrides.h>

static int _string_allocate_data(String* dest, size_t cap, int is_realloc) {
    if (cap > STRING_MAX_CAPACITY) {
        RETURN_ERROR(STRING_ENOCAP);
    }

    if (is_realloc) {
        // realloc(NULL, n) behaves like malloc(n), so moved-out strings work safely
        char* new_data = realloc(dest->data, cap + 1);
        if (!new_data) {
            RETURN_ERROR(STRING_ENOCAP);
        }
        dest->data = new_data;
    } else {
        dest->data = malloc(cap + 1);
        if (!dest->data) {
            dest->capacity = 0;
            RETURN_ERROR(STRING_ENOCAP);
        }
        dest->data[0] = '\0';
    }

    dest->capacity = cap;
    return 0;
}

static int _string_create(String* str) {
    str->data = NULL;
    str->size = 0;
    str->capacity = 0;
    return _string_allocate_data(str, STRING_INIT_CAP, 0);
}

static int _string_create_cstr(String* str, const char* src, size_t len) {
    str->data = NULL;
    str->size = 0;
    str->capacity = 0;

    PE(_string_allocate_data(str, max(len, (size_t)STRING_INIT_CAP), 0));

    if (src && len > 0) {
        memcpy(str->data, src, len);
    }
    str->data[len] = '\0';
    str->size = len;

    return 0;
}

static int _string_create_cstr_nt(String* str, const char* src) {
    size_t len = strnlen_s(src, STRING_MAX_CAPACITY + 1);
    if (len > STRING_MAX_CAPACITY) {
        RETURN_ERROR(STRING_ENOZERO);
    }
    return _string_create_cstr(str, src, len);
}

static size_t round_down_to_pow(size_t val, size_t factor) {
    return (val / factor) * factor;
}

/* Creation (stack / value) */

String string_create(void) {
    String str;
    _string_create(&str);
    return str;
}

String string_create_cstr(const char* src, size_t len) {
    String str;
    _string_create_cstr(&str, src, len);
    return str;
}

String string_create_cstr_nt(const char* src) {
    String str;
    _string_create_cstr_nt(&str, src);
    return str;
}

String string_create_move(String* src) {
    String dest = { 0 };
    string_move(&dest, src);
    return dest;
}

/* Creation (heap-allocated) */

String* string_create_alc(void) {
    String* str = malloc(sizeof(String));
    if (!str) {
        return NULL;
    }
    if (_string_create(str)) {
        free(str);
        return NULL;
    }
    return str;
}

String* string_create_alc_cstr(const char* src, size_t len) {
    String* str = malloc(sizeof(String));
    if (!str) {
        return NULL;
    }
    if (_string_create_cstr(str, src, len)) {
        free(str);
        return NULL;
    }
    return str;
}

String* string_create_alc_cstr_nt(const char* src) {
    String* str = malloc(sizeof(String));
    if (!str) {
        return NULL;
    }
    if (_string_create_cstr_nt(str, src)) {
        free(str);
        return NULL;
    }
    return str;
}

/* Destruction & ownership */

void string_destroy(String* str) {
    if (!str) {
        return;
    }
    free(str->data);
    str->data = NULL;
    str->size = 0;
    str->capacity = 0;
}

void string_destroy_alc(String* str) {
    if (!str) {
        return;
    }
    string_destroy(str);
    free(str);
}

void string_move(String* dest, String* src) {
    if (!dest || !src || dest == src) {
        return;
    }
    string_destroy(dest);

    dest->data = src->data;
    dest->size = src->size;
    dest->capacity = src->capacity;

    src->data = NULL;
    src->size = 0;
    src->capacity = 0;
}

/* Appending */

int string_append_cstr(String* dest, const char* src, size_t len) {
    if (len == 0) {
        return 0;
    }
    if (len > STRING_MAX_CAPACITY - dest->size) {
        RETURN_ERROR(STRING_ENOCAP);
    }

    if (dest->size + len > dest->capacity) {
        size_t grown = round_down_to_pow(dest->capacity, STRING_GROWTH_FACTOR) * STRING_GROWTH_FACTOR;
        size_t newcap = max(dest->size + len, max(grown, (size_t)STRING_INIT_CAP));
        if (newcap > STRING_MAX_CAPACITY) {
            newcap = STRING_MAX_CAPACITY;
        }

        PE(_string_allocate_data(dest, newcap, 1));
    }

    memcpy(dest->data + dest->size, src, len);
    dest->size += len;
    dest->data[dest->size] = '\0';

    return 0;
}

int string_append_cstr_nt(String* dest, const char* src) {
    size_t max_allowed = STRING_MAX_CAPACITY - dest->size;
    size_t len = strnlen_s(src, max_allowed + 1);
    if (len > max_allowed) {
        RETURN_ERROR(STRING_ENOZERO);
    }

    return string_append_cstr(dest, src, len);
}

int string_append_char(String* dest, char c) {
    return string_append_cstr(dest, &c, 1);
}

/* Search */

char* string_find_delim_cstr_nt(const char* src, const char* delim) {
    char* pd = NULL;
    for (const char* d = delim; *d && !(pd = strchr(src, *d)); ++d) {
    }
    return pd;
}

char* string_rfind_delim_cstr_nt(const char* src, const char* delim) {
    char* pd = NULL;
    for (const char* d = delim; *d && !(pd = strrchr(src, *d)); ++d) {
    }
    return pd;
}

static const char* _find_delim_bounded(const char* src, size_t len, const char* delim) {
    for (size_t i = 0; i < len; ++i) {
        if (strchr(delim, (unsigned char)src[i])) {
            return src + i;
        }
    }
    return NULL;
}

static const char* _rfind_delim_bounded(const char* src, size_t len, const char* delim) {
    for (size_t i = len; i > 0; --i) {
        if (strchr(delim, (unsigned char)src[i - 1])) {
            return src + (i - 1);
        }
    }
    return NULL;
}

/* Splitting */

int string_split_cstr(const char* src, size_t len, String* left, String* right, const char* delim) {
    if (!left && !right) {
        return 0;
    }
    const char* pd = _find_delim_bounded(src, len, delim);
    if (!pd) {
        return 7;
    }
    size_t pdlen = (size_t)(pd - src);
    if (left) {
        PE(_string_create_cstr(left, src, pdlen));
    }
    if (right) {
        PE(_string_create_cstr(right, pd + 1, len - 1 - pdlen));
    }
    return 0;
}

int string_rsplit_cstr(const char* src, size_t len, String* left, String* right, const char* delim) {
    if (!left && !right) {
        return 0;
    }
    const char* pd = _rfind_delim_bounded(src, len, delim);
    if (!pd) {
        return 7;
    }
    size_t pdlen = (size_t)(pd - src);
    if (left) {
        PE(_string_create_cstr(left, src, pdlen));
    }
    if (right) {
        PE(_string_create_cstr(right, pd + 1, len - 1 - pdlen));
    }
    return 0;
}

int string_split_cstr_nt(const char* src, String* left, String* right, const char* delim) {
    return string_split_cstr(src, strnlen_s(src, STRING_MAX_CAPACITY), left, right, delim);
}

int string_rsplit_cstr_nt(const char* src, String* left, String* right, const char* delim) {
    return string_rsplit_cstr(src, strnlen_s(src, STRING_MAX_CAPACITY), left, right, delim);
}

int string_split(String src, String* left, String* right, const char* delim) {
    return string_split_cstr(src.data, src.size, left, right, delim);
}

int string_rsplit(String src, String* left, String* right, const char* delim) {
    return string_rsplit_cstr(src.data, src.size, left, right, delim);
}