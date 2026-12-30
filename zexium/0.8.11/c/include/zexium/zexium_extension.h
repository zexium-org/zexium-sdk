#ifndef ZEXIUM_EXTENSION_H
#define ZEXIUM_EXTENSION_H

#include "zexium_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ZEXIUM_C_EXTENSION_ENTRY_SYMBOL "zexium_c_extension_entry"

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
    const char* plugin_id;
    const char* name;
    const char* version;
    const char* author;
    const char* description;
    int (*init)(const zexium_host_app_table_t* host);
    int (*exit)(void);
    int (*command)(const char* cmd_id);
} zexium_common_plugin_table_t;

/* エントリは `const zexium_common_plugin_table_t* zexium_c_extension_entry(void)`。 */

#ifdef __cplusplus
}
#endif

#endif /* ZEXIUM_EXTENSION_H */
