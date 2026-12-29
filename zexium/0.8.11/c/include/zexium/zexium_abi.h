#ifndef ZEXIUM_ABI_H
#define ZEXIUM_ABI_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Export macro */
#define ZEXIUM_ABI_VERSION 2

#if defined(_WIN32) || defined(__CYGWIN__)
  #define ZEXIUM_EXPORT __declspec(dllexport)
#else
  #define ZEXIUM_EXPORT __attribute__((visibility("default")))
#endif

typedef enum {
    ZEXIUM_DIMENSIONALITY_2D   = 0,
    ZEXIUM_DIMENSIONALITY_3D   = 1,
    ZEXIUM_DIMENSIONALITY_BOTH = 2
} zexium_dimensionality_t;

typedef enum {
    ZEXIUM_PARAM_FLOAT      = 0,
    ZEXIUM_PARAM_BOOL       = 1,
    ZEXIUM_PARAM_COLOR      = 2,
    ZEXIUM_PARAM_ENUM       = 3,
    ZEXIUM_PARAM_TEXT       = 4,
    ZEXIUM_PARAM_FILE_PATH  = 5,
    ZEXIUM_PARAM_TRACK      = 6,
    ZEXIUM_PARAM_SEPARATOR  = 7,
    ZEXIUM_PARAM_GROUP      = 8,
    ZEXIUM_PARAM_FOLDER     = 9,
    ZEXIUM_PARAM_BUTTON     = 10,
    ZEXIUM_PARAM_CHECK_SECTION = 11,
    ZEXIUM_PARAM_DATA       = 12,
    ZEXIUM_PARAM_TRACK_GROUP = 13
} zexium_param_kind_t;

typedef enum {
    ZEXIUM_EFFECT_IMAGE = 0,
    ZEXIUM_EFFECT_AUDIO = 1,
    ZEXIUM_EFFECT_BOTH  = 2
} zexium_effect_kind_t;

typedef struct {
    const uint8_t* ptr;
    size_t len;
} zexium_str_ref_t;

static inline zexium_str_ref_t zexium_str_ref_make(const char* s) {
    zexium_str_ref_t ref;
    if (s) {
        ref.ptr = (const uint8_t*)s;
        ref.len = strlen(s);
    } else {
        ref.ptr = NULL;
        ref.len = 0;
    }
    return ref;
}

#define ZEXIUM_STR_REF_LITERAL(s) { (const uint8_t*)(s), sizeof(s) - 1u }

static inline zexium_str_ref_t zexium_str_ref_empty(void) {
    zexium_str_ref_t ref = { NULL, 0 };
    return ref;
}

typedef struct {
    const void* ptr;
    size_t len;
} zexium_ffi_slice_t;

static inline zexium_ffi_slice_t zexium_ffi_slice_make(const void* ptr, size_t count) {
    zexium_ffi_slice_t slice;
    slice.ptr = ptr;
    slice.len = count;
    return slice;
}

typedef zexium_ffi_slice_t zexium_slang_source_t;

typedef struct {
    float x;
    float y;
    float w;
    float h;
} zexium_roi_t;

typedef struct {
    zexium_str_ref_t key;
    zexium_str_ref_t label;
    uint8_t kind; /* zexium_param_kind_t */
    float min;
    float max;
    float step;
    float default_float;
    zexium_str_ref_t enum_options;
} zexium_param_schema_t;

typedef enum {
    ZEXIUM_ACCELERATOR_BACKEND_UNKNOWN = 0,
    ZEXIUM_ACCELERATOR_BACKEND_VULKAN = 1,
    ZEXIUM_ACCELERATOR_BACKEND_METAL  = 2,
    ZEXIUM_ACCELERATOR_BACKEND_DX12   = 3,
    ZEXIUM_ACCELERATOR_BACKEND_CPU    = 4,
    ZEXIUM_ACCELERATOR_BACKEND_MOCK   = 5
} zexium_accelerator_backend_t;

/* ABI v2: raw device/queue pointers are gone. Plugins reference the
 * host import/export table by id and exchange textures only through
 * external handles. version=1 plugins are rejected at load. */
#define ZEXIUM_ACCELERATOR_HANDLE_CURRENT_VERSION 2

typedef struct {
    uint32_t version;
    uint32_t backend_kind;
    uint64_t host_table_id;
} zexium_accelerator_handle_t;

typedef struct {
    zexium_str_ref_t key;
    float value;
    uint8_t is_user_action;
} zexium_property_writeback_t;

typedef enum {
    ZEXIUM_RESOURCE_OBJECT = 0,
    ZEXIUM_RESOURCE_NAMED = 1,
    ZEXIUM_RESOURCE_FRAMEBUFFER = 2,
    ZEXIUM_RESOURCE_TEMP_BUFFER = 3,
    ZEXIUM_RESOURCE_CACHE = 4,
    ZEXIUM_RESOURCE_IMAGE = 5,
    ZEXIUM_RESOURCE_RANDOM = 6
} zexium_resource_kind_t;

typedef struct {
    uint8_t kind; /* zexium_resource_kind_t */
    zexium_str_ref_t name;
} zexium_resource_ref_t;

typedef enum {
    ZEXIUM_SHADER_VERTEX = 0,
    ZEXIUM_SHADER_FRAGMENT = 1,
    ZEXIUM_SHADER_COMPUTE = 2
} zexium_shader_stage_t;

static inline zexium_resource_ref_t zexium_resource_ref_make(uint8_t kind, zexium_str_ref_t name) {
    zexium_resource_ref_t ref = { kind, name };
    return ref;
}
static inline zexium_resource_ref_t zexium_resource_object(void) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_OBJECT, zexium_str_ref_empty());
}
static inline zexium_resource_ref_t zexium_resource_named(const char* name) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_NAMED, zexium_str_ref_make(name));
}
static inline zexium_resource_ref_t zexium_resource_framebuffer(void) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_FRAMEBUFFER, zexium_str_ref_empty());
}
static inline zexium_resource_ref_t zexium_resource_temp_buffer(void) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_TEMP_BUFFER, zexium_str_ref_empty());
}
static inline zexium_resource_ref_t zexium_resource_cache(const char* name) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_CACHE, zexium_str_ref_make(name));
}
static inline zexium_resource_ref_t zexium_resource_image(const char* path) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_IMAGE, zexium_str_ref_make(path));
}
static inline zexium_resource_ref_t zexium_resource_random(void) {
    return zexium_resource_ref_make(ZEXIUM_RESOURCE_RANDOM, zexium_str_ref_empty());
}

typedef struct {
    uint32_t group_count_x;
    uint32_t group_count_y;
    uint32_t group_count_z;
} zexium_compute_dispatch_t;

typedef struct {
    zexium_resource_ref_t resource;
    uint32_t width;
    uint32_t height;
    uint8_t valid;
} zexium_cache_image_ref_t;

typedef struct {
    zexium_cache_image_ref_t (*get_image)(const void* identifier, zexium_str_ref_t name);
    zexium_cache_image_ref_t (*create_image)(const void* identifier, zexium_str_ref_t name,
        uint32_t width, uint32_t height);
    void (*clear_image)(const void* identifier, zexium_str_ref_t name);
} zexium_cache_handle_t;

static inline zexium_cache_image_ref_t zexium_cache_get_image(
    const zexium_cache_handle_t* cache, const void* identifier, const char* name) {
    if (!cache || !cache->get_image) {
        zexium_cache_image_ref_t empty = { zexium_resource_cache(NULL), 0, 0, 0 };
        return empty;
    }
    return cache->get_image(identifier, zexium_str_ref_make(name));
}
static inline zexium_cache_image_ref_t zexium_cache_create_image(
    const zexium_cache_handle_t* cache, const void* identifier, const char* name,
    uint32_t width, uint32_t height) {
    if (!cache || !cache->create_image) {
        zexium_cache_image_ref_t empty = { zexium_resource_cache(NULL), 0, 0, 0 };
        return empty;
    }
    return cache->create_image(identifier, zexium_str_ref_make(name), width, height);
}
static inline void zexium_cache_clear_image(
    const zexium_cache_handle_t* cache, const void* identifier, const char* name) {
    if (cache && cache->clear_image) {
        cache->clear_image(identifier, zexium_str_ref_make(name));
    }
}

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_ABI_H */
