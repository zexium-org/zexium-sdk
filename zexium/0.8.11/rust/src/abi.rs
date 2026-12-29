//! Zexium Shared ABI types and low-level data structures.

pub use zexium_shared_abi::{
    AcceleratorBackend, AcceleratorHandleV2, CacheHandle, CacheImageRef, ComputeDispatch,
    Dimensionality, EffectKind, FfiSlice, ParamKind, ParamRowOwned, ParamSchema, PropertyWriteback,
    ResourceKind, ResourceRef, Roi, ShaderStage, SlangSource, StrRef, split_enum_options,
};

/// Helper function to create a static StrRef from a string literal.
#[inline(always)]
pub const fn str_ref(s: &'static str) -> StrRef {
    StrRef::from_str(s)
}

/// Helper function to create an empty StrRef.
#[inline(always)]
pub const fn empty_str_ref() -> StrRef {
    StrRef::empty()
}

/// Helper function to create an FfiSlice from a static slice.
#[inline(always)]
pub const fn ffi_slice<T>(items: &'static [T]) -> FfiSlice<T> {
    FfiSlice::from_static(items)
}

/// Builds a floating-point parameter schema entry.
pub const fn float_param(
    key: &'static str,
    label: &'static str,
    min: f32,
    max: f32,
    step: f32,
    default: f32,
) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: ParamKind::Float,
        min,
        max,
        step,
        default_float: default,
        enum_options: empty_str_ref(),
    }
}

/// Builds a boolean parameter schema entry.
pub const fn bool_param(key: &'static str, label: &'static str, default: bool) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: ParamKind::Bool,
        min: 0.0,
        max: 1.0,
        step: 1.0,
        default_float: if default { 1.0 } else { 0.0 },
        enum_options: empty_str_ref(),
    }
}

/// Builds an enum schema entry. `options` is a NUL-separated list.
pub const fn enum_param(
    key: &'static str,
    label: &'static str,
    options: StrRef,
    default_index: u32,
) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: ParamKind::Enum,
        min: 0.0,
        max: 0.0,
        step: 1.0,
        default_float: default_index as f32,
        enum_options: options,
    }
}

/// Builds a normalized color parameter schema entry.
pub const fn color_param(key: &'static str, label: &'static str) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: ParamKind::Color,
        min: 0.0,
        max: 1.0,
        step: 0.01,
        default_float: 0.0,
        enum_options: empty_str_ref(),
    }
}

/// Builds a text parameter schema entry.
pub const fn text_param(key: &'static str, label: &'static str) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: ParamKind::Text,
        min: 0.0,
        max: 0.0,
        step: 0.0,
        default_float: 0.0,
        enum_options: empty_str_ref(),
    }
}

/// Builds a file or folder parameter schema entry.
pub const fn path_param(key: &'static str, label: &'static str, folder: bool) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind: if folder {
            ParamKind::Folder
        } else {
            ParamKind::FilePath
        },
        min: 0.0,
        max: 0.0,
        step: 0.0,
        default_float: 0.0,
        enum_options: empty_str_ref(),
    }
}

/// Creates a compile-time NUL-separated enum option list.
#[macro_export]
macro_rules! enum_options {
    ($last:literal $(,)?) => { $crate::abi::str_ref($last) };
    ($first:literal, $($rest:literal),+ $(,)?) => {
        $crate::abi::str_ref(concat!($first, "\0", $crate::__enum_options_join!($($rest),+)))
    };
}

#[doc(hidden)]
#[macro_export]
macro_rules! __enum_options_join {
    ($last:literal) => { $last };
    ($first:literal, $($rest:literal),+) => {
        concat!($first, "\0", $crate::__enum_options_join!($($rest),+))
    };
}

/// Builds a schema entry for any ABI parameter kind, including host-specific marker kinds.
#[allow(clippy::too_many_arguments)]
pub const fn param_schema(
    key: &'static str,
    label: &'static str,
    kind: ParamKind,
    min: f32,
    max: f32,
    step: f32,
    default: f32,
    enum_options: StrRef,
) -> ParamSchema {
    ParamSchema {
        key: str_ref(key),
        label: str_ref(label),
        kind,
        min,
        max,
        step,
        default_float: default,
        enum_options,
    }
}

/// Builds a per-layer boolean section parameter.
pub const fn check_section_param(
    key: &'static str,
    label: &'static str,
    default: bool,
) -> ParamSchema {
    let mut schema = bool_param(key, label, default);
    schema.kind = ParamKind::CheckSection;
    schema
}
