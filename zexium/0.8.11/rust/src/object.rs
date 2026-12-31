//! Object plugin API and ergonomic metadata/vtable builders.

pub use crate::abi::{
    AcceleratorHandleV2, Dimensionality, FfiSlice, ParamSchema, SlangSource, StrRef,
};
pub use zexium_object_api::{
    AUDIO_STABLE_ID, CAMERA_STABLE_ID, DEFAULT_PROPERTY_GROUP_ID, ENTRY_SYMBOL, EntryFn,
    GROUP_CONTROL_STABLE_ID, IMAGE_STABLE_ID, LIGHT_STABLE_ID, ObjectMeta, ObjectVTable,
    PropertyGroup, RenderContext, SCENE_STABLE_ID, TEXT_STABLE_ID, UNIT_SIZE_PX, VIDEO_STABLE_ID,
};

/// Const-friendly builder for object metadata.
pub struct ObjectMetaBuilder {
    stable_id: &'static str,
    name: &'static str,
    dimensionality: Dimensionality,
    groups: FfiSlice<PropertyGroup>,
}

impl ObjectMetaBuilder {
    #[must_use]
    pub const fn new(
        stable_id: &'static str,
        name: &'static str,
        dimensionality: Dimensionality,
        groups: &'static [PropertyGroup],
    ) -> Self {
        Self {
            stable_id,
            name,
            dimensionality,
            groups: FfiSlice::from_static(groups),
        }
    }
    #[must_use]
    pub const fn build(self) -> ObjectMeta {
        ObjectMeta {
            stable_id: StrRef::from_str(self.stable_id),
            name: StrRef::from_str(self.name),
            dimensionality: self.dimensionality,
            property_groups: self.groups,
        }
    }
}

/// Creates a property group backed by a static schema slice.
#[must_use]
pub const fn property_group(id: &'static str, schema: &'static [ParamSchema]) -> PropertyGroup {
    PropertyGroup {
        group_id: StrRef::from_str(id),
        schema: FfiSlice::from_static(schema),
    }
}

/// Builder that initializes optional object callbacks to `None`.
pub struct ObjectVTableBuilder {
    meta: unsafe extern "C" fn() -> *const ObjectMeta,
    vertex_count: unsafe extern "C" fn() -> u32,
    slang: unsafe extern "C" fn() -> SlangSource,
    render: unsafe extern "C" fn(*const RenderContext),
    read_ref_layer: Option<unsafe extern "C" fn(*const RenderContext, u32) -> u32>,
    setup_accelerator: Option<unsafe extern "C" fn(*const AcceleratorHandleV2) -> u32>,
}

impl ObjectVTableBuilder {
    pub const fn new(
        meta: unsafe extern "C" fn() -> *const ObjectMeta,
        vertex_count: unsafe extern "C" fn() -> u32,
        slang: unsafe extern "C" fn() -> SlangSource,
        render: unsafe extern "C" fn(*const RenderContext),
    ) -> Self {
        Self {
            meta,
            vertex_count,
            slang,
            render,
            read_ref_layer: None,
            setup_accelerator: None,
        }
    }
    #[must_use]
    pub const fn read_ref_layer(
        mut self,
        f: unsafe extern "C" fn(*const RenderContext, u32) -> u32,
    ) -> Self {
        self.read_ref_layer = Some(f);
        self
    }
    #[must_use]
    pub const fn setup_accelerator(
        mut self,
        f: unsafe extern "C" fn(*const AcceleratorHandleV2) -> u32,
    ) -> Self {
        self.setup_accelerator = Some(f);
        self
    }
    #[must_use]
    pub const fn build(self) -> ObjectVTable {
        ObjectVTable {
            meta: self.meta,
            vertex_count: self.vertex_count,
            slang: self.slang,
            render: self.render,
            read_ref_layer: self.read_ref_layer,
            setup_accelerator: self.setup_accelerator,
        }
    }
}

/// A borrowed view of the raw context passed to an object render callback.
/// ABI v2 carries no raw GPU pointers; drawing is declared via Slang.
#[derive(Clone, Copy)]
pub struct ObjectRenderContext<'a>(&'a RenderContext);

impl<'a> ObjectRenderContext<'a> {
    /// # Safety
    /// `raw` must be a valid context for the duration of `'a`.
    #[must_use]
    pub const unsafe fn from_raw(raw: &'a RenderContext) -> Self {
        Self(raw)
    }
    #[must_use]
    pub const fn raw(self) -> &'a RenderContext {
        self.0
    }
    #[must_use]
    pub const fn version(self) -> u32 {
        self.0.version
    }
    #[must_use]
    pub const fn mvp_matrix(self) -> &'a [f32; 16] {
        &self.0.mvp_matrix
    }
    #[must_use]
    pub const fn vertex_count(self) -> u32 {
        self.0.vertex_count
    }
    #[must_use]
    pub const fn opacity(self) -> f32 {
        self.0.opacity
    }
    #[must_use]
    pub const fn depth_enabled(self) -> bool {
        self.0.depth_enabled
    }
    #[must_use]
    pub const fn ref_layer_texture_count(self) -> u32 {
        self.0.ref_layer_texture_count
    }
}
