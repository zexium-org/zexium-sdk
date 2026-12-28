#ifndef ZEXIUM_EXPRESSION_H
#define ZEXIUM_EXPRESSION_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float (*get_property)(size_t object_id, zexium_str_ref_t prop_name, float fallback);
    double (*get_time_seconds)(void);
    int32_t (*get_frame)(void);
    float (*get_fps)(void);
    int32_t (*get_object_layer)(size_t object_id);
} zexium_expression_host_vtable_t;

typedef struct {
    zexium_str_ref_t id;
    zexium_str_ref_t name;
    zexium_str_ref_t version;
} zexium_expression_engine_meta_t;

typedef struct {
    size_t object_id;
    int32_t frame;
    double time_seconds;
    float current_value;
} zexium_expression_eval_context_t;

typedef struct {
    const zexium_expression_engine_meta_t* (*meta)(void);
    void (*bind_host)(const zexium_expression_host_vtable_t* host);
    uint64_t (*compile)(zexium_str_ref_t script);
    float (*evaluate)(uint64_t handle, const zexium_expression_eval_context_t* ctx);
    void (*release)(uint64_t handle);
} zexium_expression_engine_vtable_t;

#define ZEXIUM_EXPRESSION_ENGINE_ENTRY_SYMBOL "zexium_expression_engine_entry"
typedef const zexium_expression_engine_vtable_t* (*zexium_expression_engine_entry_fn)(void);

/* Prototype for plugin implementation */
ZEXIUM_EXPORT const zexium_expression_engine_vtable_t* zexium_expression_engine_entry(void);

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_EXPRESSION_H */
