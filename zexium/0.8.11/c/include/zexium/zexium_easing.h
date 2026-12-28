#ifndef ZEXIUM_EASING_H
#define ZEXIUM_EASING_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t frame;
    float value;
    const uint8_t* payload_ptr;
    size_t payload_len;
} zexium_keyframe_t;

typedef struct {
    zexium_str_ref_t id;
    zexium_str_ref_t name;
} zexium_easing_engine_meta_t;

typedef enum {
    ZEXIUM_EDIT_RESULT_CANCEL  = 0,
    ZEXIUM_EDIT_RESULT_SUCCESS = 1
} zexium_edit_result_code_t;

typedef struct {
    uint32_t code; /* zexium_edit_result_code_t */
    zexium_keyframe_t* keyframes_ptr;
    size_t count;
} zexium_edit_result_t;

typedef struct {
    const zexium_easing_engine_meta_t* (*meta)(void);
    float (*evaluate)(
        const zexium_keyframe_t* keyframes_ptr,
        size_t count,
        int32_t frame,
        float fallback
    );
    void (*open_editor_window)(
        const void* host_window_handle,
        const zexium_keyframe_t* keyframes_ptr,
        size_t count,
        void (*on_complete)(void* user_data, zexium_edit_result_t result),
        void* user_data
    );
    void (*serialize)(
        const zexium_keyframe_t* keyframes_ptr,
        size_t count,
        uint8_t** out_ptr,
        size_t* out_len
    );
    void (*deserialize)(
        const uint8_t* bytes_ptr,
        size_t len,
        zexium_keyframe_t** out_keyframes,
        size_t* out_count
    );
    void (*free_bytes)(uint8_t* ptr, size_t len);
    void (*free_keyframes)(zexium_keyframe_t* ptr, size_t count);
} zexium_easing_engine_vtable_t;

#define ZEXIUM_EASING_ENGINE_ENTRY_SYMBOL "zexium_easing_engine_entry"
typedef const zexium_easing_engine_vtable_t* (*zexium_easing_engine_entry_fn)(void);

/* Prototype for plugin implementation */
ZEXIUM_EXPORT const zexium_easing_engine_vtable_t* zexium_easing_engine_entry(void);

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_EASING_H */
