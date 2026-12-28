#ifndef ZEXIUM_OBJECT_H
#define ZEXIUM_OBJECT_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ZEXIUM_DEFAULT_PROPERTY_GROUP_ID "default"
#define ZEXIUM_UNIT_SIZE_PX 200.0f

typedef struct {
    zexium_str_ref_t group_id;
    zexium_ffi_slice_t schema; /* slice of zexium_param_schema_t */
} zexium_property_group_t;

typedef struct {
    zexium_str_ref_t stable_id;
    zexium_str_ref_t name;
    uint8_t dimensionality; /* zexium_dimensionality_t */
    zexium_ffi_slice_t property_groups; /* slice of zexium_property_group_t */
} zexium_object_meta_t;

typedef struct {
    uint32_t version;
    void* render_pass_ptr;
    const void* bind_group_ptr;
    uint32_t vertex_count;
    float mvp_matrix[16];
    float opacity;
    bool depth_enabled;
    const void* ref_layer_texture_ptr;
    uint32_t ref_layer_texture_count;
} zexium_render_context_t;

typedef struct {
    const zexium_object_meta_t* (*meta)(void);
    uint32_t (*vertex_count)(void);
    zexium_wgsl_source_t (*wgsl)(void);
    void (*render)(const zexium_render_context_t* ctx);
    const void* (*read_ref_layer)(const zexium_render_context_t* ctx, uint32_t index);
    uint32_t (*setup_accelerator)(const zexium_accelerator_handle_t* accelerator);
} zexium_object_vtable_t;

#define ZEXIUM_OBJECT_ENTRY_SYMBOL "zexium_object_entry_v2"
typedef const zexium_object_vtable_t* (*zexium_object_entry_fn)(void);

/* Prototype for plugin implementation */
ZEXIUM_EXPORT const zexium_object_vtable_t* zexium_object_entry_v2(void);

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_OBJECT_H */
