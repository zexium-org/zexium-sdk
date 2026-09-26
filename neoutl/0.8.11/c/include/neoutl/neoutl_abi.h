#ifndef NEOUTL_ABI_H
#define NEOUTL_ABI_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Export macro */
#define NEOUTL_ABI_VERSION 2

#if defined(_WIN32) || defined(__CYGWIN__)
  #define NEOUTL_EXPORT __declspec(dllexport)
#else
  #define NEOUTL_EXPORT __attribute__((visibility("default")))
#endif

typedef enum {
    NEOUTL_DIMENSIONALITY_2D   = 0,
    NEOUTL_DIMENSIONALITY_3D   = 1,
    NEOUTL_DIMENSIONALITY_BOTH = 2
} neoutl_dimensionality_t;

typedef enum {
    NEOUTL_PARAM_FLOAT      = 0,
    NEOUTL_PARAM_BOOL       = 1,
    NEOUTL_PARAM_COLOR      = 2,
    NEOUTL_PARAM_ENUM       = 3,
    NEOUTL_PARAM_TEXT       = 4,
    NEOUTL_PARAM_FILE_PATH  = 5,
    NEOUTL_PARAM_TRACK      = 6,
    NEOUTL_PARAM_SEPARATOR  = 7,
    NEOUTL_PARAM_GROUP      = 8,
    NEOUTL_PARAM_FOLDER     = 9,
    NEOUTL_PARAM_BUTTON     = 10,
    NEOUTL_PARAM_CHECK_SECTION = 11,
    NEOUTL_PARAM_DATA       = 12,
    NEOUTL_PARAM_TRACK_GROUP = 13
} neoutl_param_kind_t;

typedef enum {
    NEOUTL_EFFECT_IMAGE = 0,
    NEOUTL_EFFECT_AUDIO = 1,
    NEOUTL_EFFECT_BOTH  = 2
} neoutl_effect_kind_t;

typedef struct {
    const uint8_t* ptr;
    size_t len;
} neoutl_str_ref_t;

static inline neoutl_str_ref_t neoutl_str_ref_make(const char* s) {
    neoutl_str_ref_t ref;
    if (s) {
        ref.ptr = (const uint8_t*)s;
        ref.len = strlen(s);
    } else {
        ref.ptr = NULL;
        ref.len = 0;
    }
    return ref;
}

#define NEOUTL_STR_REF_LITERAL(s) { (const uint8_t*)(s), sizeof(s) - 1u }

static inline neoutl_str_ref_t neoutl_str_ref_empty(void) {
    neoutl_str_ref_t ref = { NULL, 0 };
    return ref;
}

typedef struct {
    const void* ptr;
    size_t len;
} neoutl_ffi_slice_t;

static inline neoutl_ffi_slice_t neoutl_ffi_slice_make(const void* ptr, size_t count) {
    neoutl_ffi_slice_t slice;
    slice.ptr = ptr;
    slice.len = count;
    return slice;
}

typedef neoutl_ffi_slice_t neoutl_wgsl_source_t;

typedef struct {
    float x;
    float y;
    float w;
    float h;
} neoutl_roi_t;

typedef struct {
    neoutl_str_ref_t key;
    neoutl_str_ref_t label;
    uint8_t kind; /* neoutl_param_kind_t */
    float min;
    float max;
    float step;
    float default_float;
    neoutl_str_ref_t enum_options;
} neoutl_param_schema_t;

typedef enum {
    NEOUTL_ACCELERATOR_BACKEND_UNKNOWN = 0,
    NEOUTL_ACCELERATOR_BACKEND_VULKAN = 1,
    NEOUTL_ACCELERATOR_BACKEND_METAL  = 2,
    NEOUTL_ACCELERATOR_BACKEND_DX12   = 3,
    NEOUTL_ACCELERATOR_BACKEND_CPU    = 4,
    NEOUTL_ACCELERATOR_BACKEND_MOCK   = 5
} neoutl_accelerator_backend_t;

#define NEOUTL_ACCELERATOR_HANDLE_CURRENT_VERSION 1

typedef struct {
    uint32_t version;
    uint32_t backend_kind;
    const void* device_ptr;
    const void* queue_ptr;
} neoutl_accelerator_handle_t;

typedef struct {
    neoutl_str_ref_t key;
    float value;
    uint8_t is_user_action;
} neoutl_property_writeback_t;

typedef enum {
    NEOUTL_RESOURCE_OBJECT = 0,
    NEOUTL_RESOURCE_NAMED = 1,
    NEOUTL_RESOURCE_FRAMEBUFFER = 2,
    NEOUTL_RESOURCE_TEMP_BUFFER = 3,
    NEOUTL_RESOURCE_CACHE = 4,
    NEOUTL_RESOURCE_IMAGE = 5,
    NEOUTL_RESOURCE_RANDOM = 6
} neoutl_resource_kind_t;

typedef struct {
    uint8_t kind; /* neoutl_resource_kind_t */
    neoutl_str_ref_t name;
} neoutl_resource_ref_t;

typedef enum {
    NEOUTL_SHADER_VERTEX = 0,
    NEOUTL_SHADER_FRAGMENT = 1,
    NEOUTL_SHADER_COMPUTE = 2
} neoutl_shader_stage_t;

static inline neoutl_resource_ref_t neoutl_resource_ref_make(uint8_t kind, neoutl_str_ref_t name) {
    neoutl_resource_ref_t ref = { kind, name };
    return ref;
}
static inline neoutl_resource_ref_t neoutl_resource_object(void) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_OBJECT, neoutl_str_ref_empty());
}
static inline neoutl_resource_ref_t neoutl_resource_named(const char* name) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_NAMED, neoutl_str_ref_make(name));
}
static inline neoutl_resource_ref_t neoutl_resource_framebuffer(void) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_FRAMEBUFFER, neoutl_str_ref_empty());
}
static inline neoutl_resource_ref_t neoutl_resource_temp_buffer(void) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_TEMP_BUFFER, neoutl_str_ref_empty());
}
static inline neoutl_resource_ref_t neoutl_resource_cache(const char* name) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_CACHE, neoutl_str_ref_make(name));
}
static inline neoutl_resource_ref_t neoutl_resource_image(const char* path) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_IMAGE, neoutl_str_ref_make(path));
}
static inline neoutl_resource_ref_t neoutl_resource_random(void) {
    return neoutl_resource_ref_make(NEOUTL_RESOURCE_RANDOM, neoutl_str_ref_empty());
}

typedef struct {
    uint32_t group_count_x;
    uint32_t group_count_y;
    uint32_t group_count_z;
} neoutl_compute_dispatch_t;

typedef struct {
    neoutl_resource_ref_t resource;
    uint32_t width;
    uint32_t height;
    uint8_t valid;
} neoutl_cache_image_ref_t;

typedef struct {
    neoutl_cache_image_ref_t (*get_image)(const void* identifier, neoutl_str_ref_t name);
    neoutl_cache_image_ref_t (*create_image)(const void* identifier, neoutl_str_ref_t name,
        uint32_t width, uint32_t height);
    void (*clear_image)(const void* identifier, neoutl_str_ref_t name);
} neoutl_cache_handle_t;

static inline neoutl_cache_image_ref_t neoutl_cache_get_image(
    const neoutl_cache_handle_t* cache, const void* identifier, const char* name) {
    if (!cache || !cache->get_image) {
        neoutl_cache_image_ref_t empty = { neoutl_resource_cache(NULL), 0, 0, 0 };
        return empty;
    }
    return cache->get_image(identifier, neoutl_str_ref_make(name));
}
static inline neoutl_cache_image_ref_t neoutl_cache_create_image(
    const neoutl_cache_handle_t* cache, const void* identifier, const char* name,
    uint32_t width, uint32_t height) {
    if (!cache || !cache->create_image) {
        neoutl_cache_image_ref_t empty = { neoutl_resource_cache(NULL), 0, 0, 0 };
        return empty;
    }
    return cache->create_image(identifier, neoutl_str_ref_make(name), width, height);
}
static inline void neoutl_cache_clear_image(
    const neoutl_cache_handle_t* cache, const void* identifier, const char* name) {
    if (cache && cache->clear_image) {
        cache->clear_image(identifier, neoutl_str_ref_make(name));
    }
}

#ifdef __cplusplus
}
#endif

#endif /* NEOUTL_ABI_H */
