//! Macros for exporting Zexium plugin entry points.

/// Exports an Extension plugin entry point (`zexium_extension_create`).
///
/// # Example
/// ```rust,ignore
/// #[derive(Default)]
/// struct MySuperPlugin;
/// impl ExtensionPlugin for MySuperPlugin { ... }
///
/// zexium_sdk::export_extension!(MySuperPlugin);
/// ```
#[macro_export]
macro_rules! export_extension {
    ($plugin_ty:ty) => {
        #[unsafe(no_mangle)]
        pub fn zexium_extension_create() -> Box<dyn $crate::extension::ExtensionPlugin> {
            Box::new(<$plugin_ty as ::std::default::Default>::default())
        }
    };
    (new: $constructor:expr) => {
        #[unsafe(no_mangle)]
        pub fn zexium_extension_create() -> Box<dyn $crate::extension::ExtensionPlugin> {
            Box::new($constructor)
        }
    };
}

/// Exports an Effect plugin entry point (`zexium_effect_entry_abi2`).
///
/// # Example
/// ```rust,ignore
/// zexium_sdk::export_effect!(get_vtable);
/// ```
#[macro_export]
macro_rules! export_effect {
    ($vtable_getter:path) => {
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn zexium_effect_entry_abi2() -> *const $crate::effect::EffectVTable {
            $vtable_getter()
        }
    };
}

/// Exports an Object plugin entry point (`zexium_object_entry_abi2`).
///
/// # Example
/// ```rust,ignore
/// zexium_sdk::export_object!(get_vtable);
/// ```
#[macro_export]
macro_rules! export_object {
    ($vtable_getter:path) => {
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn zexium_object_entry_abi2() -> *const $crate::object::ObjectVTable {
            $vtable_getter()
        }
    };
}

/// Exports an Easing engine plugin entry point (`zexium_easing_engine_entry`).
///
/// # Example
/// ```rust,ignore
/// zexium_sdk::export_easing!(get_vtable);
/// ```
#[macro_export]
macro_rules! export_easing {
    ($vtable_getter:path) => {
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn zexium_easing_engine_entry()
        -> *const $crate::easing::EasingEngineVTable {
            $vtable_getter()
        }
    };
}

/// Exports an Expression engine plugin entry point (`zexium_expression_engine_entry`).
///
/// # Example
/// ```rust,ignore
/// zexium_sdk::export_expression!(get_vtable);
/// ```
#[macro_export]
macro_rules! export_expression {
    ($vtable_getter:path) => {
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn zexium_expression_engine_entry()
        -> *const $crate::expression::ExpressionEngineVTable {
            $vtable_getter()
        }
    };
}
