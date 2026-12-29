#ifndef ZEXIUM_EFFECT_H
#define ZEXIUM_EFFECT_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef zexium_param_schema_t zexium_effect_param_schema_t;

typedef struct {
    zexium_str_ref_t id;
    zexium_str_ref_t name;
    zexium_str_ref_t category;
    zexium_ffi_slice_t param_schema; /* slice of zexium_effect_param_schema_t */
    uint8_t kind; /* zexium_effect_kind_t */
    zexium_str_ref_t author;
    zexium_str_ref_t description;
    zexium_str_ref_t uuid;
    uint8_t is_dummy;
    uint8_t use_composition_camera;
} zexium_effect_meta_t;

typedef struct {
    const zexium_cache_handle_t* cache;
    const void* cache_identifier;
    uint32_t (*exec_pixelshader)(const uint8_t* data, size_t data_len,
        zexium_resource_ref_t target, const zexium_resource_ref_t* resources,
        uint32_t resource_count, const uint8_t* constant, size_t constant_len);
    uint32_t (*exec_computeshader)(const uint8_t* data, size_t data_len,
        const zexium_resource_ref_t* targets, uint32_t target_count,
        const zexium_resource_ref_t* resources, uint32_t resource_count,
        const uint8_t* constant, size_t constant_len, zexium_compute_dispatch_t dispatch);
    uint32_t (*get_resource_size)(zexium_resource_ref_t resource, uint32_t* width, uint32_t* height);
    uint32_t (*get_resource_data)(zexium_resource_ref_t resource, uint8_t* buffer,
        uint32_t width, uint32_t height, uint32_t pitch);
    uint32_t (*set_resource_data)(zexium_resource_ref_t resource, const uint8_t* buffer,
        uint32_t width, uint32_t height, uint32_t pitch);
    uint32_t (*release_resource)(zexium_resource_ref_t resource);
} zexium_effect_render_context_t;

typedef struct {
    const zexium_effect_meta_t* (*meta)(void);
    zexium_slang_source_t (*slang)(void);
    uint32_t (*uniform_size)(void);
    void (*pack_uniform)(const float* params_ptr, uint32_t count, uint8_t* out_ptr);
    uint32_t (*requires_texture_param)(void);
    zexium_slang_source_t (*vertex_slang)(void);
    zexium_slang_source_t (*compute_slang)(void);
    zexium_compute_dispatch_t (*compute_dispatch)(const float* params_ptr, uint32_t count,
        uint32_t width, uint32_t height);
    uint32_t (*custom_render)(const zexium_effect_render_context_t* ctx,
        const float* params_ptr, uint32_t count);
    zexium_roi_t (*calc_roi)(zexium_roi_t base, const float* params_ptr, uint32_t count,
        int64_t layer_time_us, float downsample_x, float downsample_y);
    uint32_t (*is_need_render_frame)(const float* params_ptr, uint32_t count, int64_t layer_time_us);
    uint32_t (*process_audio)(float* samples_ptr, uint32_t sample_count,
        const float* params_ptr, uint32_t param_count);
    void (*on_property_edited)(const float* params_ptr, uint32_t count);
    void (*on_property_restored)(const float* params_ptr, uint32_t count);
    uint32_t (*poll_writeback)(zexium_property_writeback_t* out_ptr, uint32_t out_cap);
    uint32_t (*setup_accelerator)(const zexium_accelerator_handle_t* accelerator);
} zexium_effect_vtable_t;

#define ZEXIUM_EFFECT_ENTRY_SYMBOL "zexium_effect_entry_abi2"
typedef const zexium_effect_vtable_t* (*zexium_effect_entry_fn)(void);

static inline uint32_t zexium_uniform_size_std(uint32_t count) {
    return ((count + 3) / 4) * 16;
}

static inline void zexium_pack_uniform_std(const float* params, uint32_t count, uint8_t* out_ptr) {
    uint32_t total = zexium_uniform_size_std(count);
    memset(out_ptr, 0, total);
    if (params && count > 0) {
        memcpy(out_ptr, params, count * sizeof(float));
    }
}

/* Prototype for plugin implementation */
ZEXIUM_EXPORT const zexium_effect_vtable_t* zexium_effect_entry_abi2(void);

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_EFFECT_H */
