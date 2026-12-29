//! Commonly used types, traits, and macros across all Zexium plugin kinds.

pub use crate::abi::{
    AcceleratorBackend, AcceleratorHandleV2, CacheHandle, CacheImageRef, ComputeDispatch,
    Dimensionality, EffectKind, FfiSlice, ParamKind, ParamSchema, PropertyWriteback, ResourceKind,
    ResourceRef, Roi, ShaderStage, SlangSource, StrRef, bool_param, check_section_param,
    color_param, empty_str_ref, enum_param, ffi_slice, float_param, param_schema, path_param,
    str_ref, text_param,
};

pub use crate::effect::{
    EffectCache, EffectMeta, EffectMetaBuilder, EffectParamSchema, EffectParams, EffectRenderApi,
    EffectRenderContext, EffectVTable, EffectVTableBuilder, RenderError, pack_uniform_std,
    uniform_size_std,
};

pub use crate::object::{
    ObjectMeta, ObjectMetaBuilder, ObjectRenderContext, ObjectVTable, ObjectVTableBuilder,
    PropertyGroup, RenderContext, property_group,
};

pub use crate::easing::{EasingEngineMeta, EasingEngineVTable, KeyframeC};

pub use crate::expression::{
    ExpressionEngineMeta, ExpressionEngineVTable, ExpressionEvalContext, ExpressionHostVTable,
};

pub use crate::extension::{
    CommandDescriptor, EditSession, EffectInfo, ExtensionContext, ExtensionEvent,
    ExtensionMetadata, ExtensionPlugin, FileDropDescriptor, MenuBarSection, MenuItemDescriptor,
    MenuLocation, ObjectInfo, PanelDescriptor, PanelPlacement, PreviewOverlayContext,
    ProjectStorage, TimelineOverlayContext,
};

pub use crate::{
    enum_options, export_easing, export_effect, export_expression, export_extension, export_object,
};
