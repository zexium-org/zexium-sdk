#ifndef ZEXIUM_EXTENSION_H
#define ZEXIUM_EXTENSION_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ZEXIUM_EXTENSION_ENTRY_SYMBOL "zexium_extension_create"
#define ZEXIUM_EXTENSION_API_VERSION 1

/* AviUtl2 C ABI Compatibility Layer */
typedef void* aviutl2_object_handle_t;
typedef void* aviutl2_effect_handle_t;

typedef struct {
    int layer;
    int start;
    int end;
} aviutl2_object_layer_frame_t;

typedef struct {
    int video_track_num;
    int audio_track_num;
    double total_time;
    int width;
    int height;
} aviutl2_media_info_t;

typedef struct {
    const uint16_t* mode;
    double* param;
    int param_num;
    bool accelerate;
    bool decelerate;
    bool twopoint;
    bool timecontrol;
    int group_num;
    int group_index;
} aviutl2_track_info_t;

typedef struct {
    const uint16_t* mode;
    int* param;
    int param_num;
} aviutl2_check_info_t;

typedef struct {
    void* exdata_ptr;
    int exdata_use;
    int exdata_size;
} aviutl2_exdata_info_t;

typedef struct {
    const char* font_name;
    int font_size;
    int weight;
    bool italic;
    bool underline;
} aviutl2_font_info_t;

typedef struct {
    int struct_size;
    const char* app_name;
    int version;
    void (*show_toast)(const char* message);
    void (*log_info)(const char* message);
    void (*log_error)(const char* message);
} zexium_host_app_table_t;

typedef struct {
    int struct_size;
    int (*get_current_frame)(void);
    void (*set_current_frame)(int frame);
    int (*get_scene_count)(void);
    int (*get_current_scene)(void);
    void (*set_current_scene)(int scene_id);
    int (*get_object_count)(void);
    int (*create_text_object)(const char* text, int layer, int start, int duration);
    int (*create_shape_object)(const char* shape_type, int layer, int start, int duration);
    void (*delete_object)(int object_id);
    void (*move_object)(int object_id, int layer, int start);
} zexium_edit_handle_t;

typedef struct {
    int struct_size;
    const char* name;
    int start_frame;
    int end_frame;
    int layer_count;
} zexium_edit_section_t;

typedef struct {
    int struct_size;
    const char* file_path;
    int (*load)(const char* path);
    int (*save)(const char* path);
} zexium_project_file_t;

typedef struct {
    int struct_size;
    const char* plugin_id;
    const char* name;
    const char* version;
    const char* author;
    const char* description;
    int (*init)(const zexium_host_app_table_t* host);
    int (*exit)(void);
    int (*command)(const char* cmd_id);
} zexium_common_plugin_table_t;

/* ---- 設定/テーマ取得API ---- */

typedef struct {
    const uint16_t* name;
    float size;
} zexium_config_font_info_t;

typedef struct zexium_config_handle_s zexium_config_handle_t;
struct zexium_config_handle_s {
    const uint16_t* app_data_path;

    /* InitializeConfig()を定義したファイルのセクションから訳文を取得する。未定義時はtextをそのまま返す。 */
    const uint16_t* (*translate)(zexium_config_handle_t* handle, const uint16_t* text);

    /* 任意セクションから訳文を取得する。未定義時はtextをそのまま返す。 */
    const uint16_t* (*get_language_text)(
        zexium_config_handle_t* handle, const uint16_t* section, const uint16_t* text);

    /* style.confの[Font]からkeyのフォント情報を取得する。戻り値は次回呼び出しまで有効。 */
    const zexium_config_font_info_t* (*get_font_info)(zexium_config_handle_t* handle, const char* key);

    /* style.confの[Color]からkeyの色コード(先頭色)を取得する。未取得時は0。 */
    uint32_t (*get_color_code)(zexium_config_handle_t* handle, const char* key);

    /* style.confの[Layout]からkeyのサイズを取得する。未取得時は0。 */
    int (*get_layout_size)(zexium_config_handle_t* handle, const char* key);

    /* style.confの[Color]からkeyのindex番目の色コードを取得する。index=-1で登録色数を返す。 */
    uint32_t (*get_color_code_index)(zexium_config_handle_t* handle, const char* key, int index);
};

/* ---- スクリプト関数登録API ---- */

typedef enum {
    ZEXIUM_SCRIPT_VALUE_NIL     = 0,
    ZEXIUM_SCRIPT_VALUE_BOOLEAN = 1,
    ZEXIUM_SCRIPT_VALUE_INTEGER = 2,
    ZEXIUM_SCRIPT_VALUE_NUMBER  = 3,
    ZEXIUM_SCRIPT_VALUE_STRING  = 4
} zexium_script_value_kind_t;

typedef struct {
    zexium_script_value_kind_t kind;
    union {
        bool boolean;
        int64_t integer;
        double number;
        zexium_str_ref_t string;
    } as;
} zexium_script_value_t;

typedef struct {
    const zexium_script_value_t* values;
    size_t len;
} zexium_script_args_t;

/*
 * スクリプトから呼び出される関数。
 * out_values, out_capacity	: 戻り値の書き込み先バッファと要素数上限
 * 戻り値			: 書き込んだ戻り値の数 (負値はエラーを表す)
 */
typedef int (*zexium_script_fn_t)(
    const zexium_script_args_t* args, zexium_script_value_t* out_values, size_t out_capacity);

typedef struct {
    const char* name;
    zexium_script_fn_t func;
} zexium_script_function_descriptor_t;

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_EXTENSION_H */
