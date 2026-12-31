//! Public effect plugin ABI and ergonomic helpers.

pub use crate::abi::{
    AcceleratorBackend, AcceleratorHandleV2, CacheHandle, CacheImageRef, ComputeDispatch,
    EffectKind, FfiSlice, ParamKind, ParamSchema, PropertyWriteback, ResourceKind, ResourceRef,
    Roi, ShaderStage, SlangSource, StrRef,
};
pub use zexium_effect_api::{
    ENTRY_SYMBOL, EffectMeta, EffectParamSchema, EffectRenderContext, EffectVTable, EntryFn,
    audio::{AudioBlock, AudioProcessor, AudioVTable, Block},
    pack_uniform_std,
    placement::{Placement, PlacementFn},
    uniform_size_std,
};

/// Const-friendly builder for effect metadata.
pub struct EffectMetaBuilder {
    id: &'static str,
    name: &'static str,
    category: &'static str,
    schema: FfiSlice<EffectParamSchema>,
    kind: EffectKind,
    author: StrRef,
    description: StrRef,
    uuid: StrRef,
    is_dummy: u8,
    use_composition_camera: u8,
}

impl EffectMetaBuilder {
    #[must_use]
    pub const fn new(
        id: &'static str,
        name: &'static str,
        category: &'static str,
        schema: &'static [EffectParamSchema],
        kind: EffectKind,
    ) -> Self {
        Self {
            id,
            name,
            category,
            schema: FfiSlice::from_static(schema),
            kind,
            author: StrRef::empty(),
            description: StrRef::empty(),
            uuid: StrRef::empty(),
            is_dummy: 0,
            use_composition_camera: 0,
        }
    }

    #[must_use]
    pub const fn author(mut self, value: &'static str) -> Self {
        self.author = StrRef::from_str(value);
        self
    }
    #[must_use]
    pub const fn description(mut self, value: &'static str) -> Self {
        self.description = StrRef::from_str(value);
        self
    }
    #[must_use]
    pub const fn uuid(mut self, value: &'static str) -> Self {
        self.uuid = StrRef::from_str(value);
        self
    }
    #[must_use]
    pub const fn dummy(mut self, value: bool) -> Self {
        self.is_dummy = value as u8;
        self
    }
    #[must_use]
    pub const fn use_composition_camera(mut self, value: bool) -> Self {
        self.use_composition_camera = value as u8;
        self
    }
    #[must_use]
    pub const fn build(self) -> EffectMeta {
        EffectMeta {
            id: StrRef::from_str(self.id),
            name: StrRef::from_str(self.name),
            category: StrRef::from_str(self.category),
            param_schema: self.schema,
            kind: self.kind,
            author: self.author,
            description: self.description,
            uuid: self.uuid,
            is_dummy: self.is_dummy,
            use_composition_camera: self.use_composition_camera,
        }
    }
}

/// Builder that initializes every optional callback to `None` and exposes the full ABI.
pub struct EffectVTableBuilder {
    meta: unsafe extern "C" fn() -> *const EffectMeta,
    slang: unsafe extern "C" fn() -> SlangSource,
    uniform_size: unsafe extern "C" fn() -> u32,
    pack_uniform: unsafe extern "C" fn(*const f32, u32, *mut u8),
    requires_texture_param: Option<unsafe extern "C" fn() -> u32>,
    vertex_slang: Option<unsafe extern "C" fn() -> SlangSource>,
    compute_slang: Option<unsafe extern "C" fn() -> SlangSource>,
    compute_dispatch: Option<unsafe extern "C" fn(*const f32, u32, u32, u32) -> ComputeDispatch>,
    custom_render: Option<unsafe extern "C" fn(*const EffectRenderContext, *const f32, u32) -> u32>,
    calc_roi: Option<unsafe extern "C" fn(Roi, *const f32, u32, i64, f32, f32) -> Roi>,
    is_need_render_frame: Option<unsafe extern "C" fn(*const f32, u32, i64) -> u32>,
    audio: Option<&'static AudioVTable>,
    placement: Option<PlacementFn>,
    on_property_edited: Option<unsafe extern "C" fn(*const f32, u32)>,
    on_property_restored: Option<unsafe extern "C" fn(*const f32, u32)>,
    poll_writeback: Option<unsafe extern "C" fn(*mut PropertyWriteback, u32) -> u32>,
    setup_accelerator: Option<unsafe extern "C" fn(*const AcceleratorHandleV2) -> u32>,
}

impl EffectVTableBuilder {
    pub const fn new(
        meta: unsafe extern "C" fn() -> *const EffectMeta,
        slang: unsafe extern "C" fn() -> SlangSource,
        uniform_size: unsafe extern "C" fn() -> u32,
        pack_uniform: unsafe extern "C" fn(*const f32, u32, *mut u8),
    ) -> Self {
        Self {
            meta,
            slang,
            uniform_size,
            pack_uniform,
            requires_texture_param: None,
            vertex_slang: None,
            compute_slang: None,
            compute_dispatch: None,
            custom_render: None,
            calc_roi: None,
            is_need_render_frame: None,
            audio: None,
            placement: None,
            on_property_edited: None,
            on_property_restored: None,
            poll_writeback: None,
            setup_accelerator: None,
        }
    }
    #[must_use]
    pub const fn requires_texture_param(mut self, f: unsafe extern "C" fn() -> u32) -> Self {
        self.requires_texture_param = Some(f);
        self
    }
    #[must_use]
    pub const fn vertex_slang(mut self, f: unsafe extern "C" fn() -> SlangSource) -> Self {
        self.vertex_slang = Some(f);
        self
    }
    /// Adds a compute Slang pass. The host uses `cs_main`, `RGBA8Unorm` storage
    /// targets first, sampled textures next, and the uniform buffer last.
    #[must_use]
    pub const fn compute(
        mut self,
        slang: unsafe extern "C" fn() -> SlangSource,
        dispatch: unsafe extern "C" fn(*const f32, u32, u32, u32) -> ComputeDispatch,
    ) -> Self {
        self.compute_slang = Some(slang);
        self.compute_dispatch = Some(dispatch);
        self
    }
    /// Adds a custom render callback. Host pixel passes use `vs_main` and
    /// `fs_main` with bindings 0/1=input texture/sampler, 2=uniform bytes,
    /// and 3/4=auxiliary texture/sampler. Targets may be Named/Temp/Cache `RGBA8Unorm` or the current Framebuffer; CPU resource data is RGBA8.
    #[must_use]
    pub const fn custom_render(
        mut self,
        f: unsafe extern "C" fn(*const EffectRenderContext, *const f32, u32) -> u32,
    ) -> Self {
        self.custom_render = Some(f);
        self
    }
    #[must_use]
    pub const fn calc_roi(
        mut self,
        f: unsafe extern "C" fn(Roi, *const f32, u32, i64, f32, f32) -> Roi,
    ) -> Self {
        self.calc_roi = Some(f);
        self
    }
    #[must_use]
    pub const fn is_need_render_frame(
        mut self,
        f: unsafe extern "C" fn(*const f32, u32, i64) -> u32,
    ) -> Self {
        self.is_need_render_frame = Some(f);
        self
    }
    #[must_use]
    pub const fn audio(mut self, table: &'static AudioVTable) -> Self {
        self.audio = Some(table);
        self
    }
    #[must_use]
    pub const fn placement(mut self, f: PlacementFn) -> Self {
        self.placement = Some(f);
        self
    }
    #[must_use]
    pub const fn on_property_edited(mut self, f: unsafe extern "C" fn(*const f32, u32)) -> Self {
        self.on_property_edited = Some(f);
        self
    }
    #[must_use]
    pub const fn on_property_restored(mut self, f: unsafe extern "C" fn(*const f32, u32)) -> Self {
        self.on_property_restored = Some(f);
        self
    }
    #[must_use]
    pub const fn poll_writeback(
        mut self,
        f: unsafe extern "C" fn(*mut PropertyWriteback, u32) -> u32,
    ) -> Self {
        self.poll_writeback = Some(f);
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
    pub const fn build(self) -> EffectVTable {
        EffectVTable {
            meta: self.meta,
            slang: self.slang,
            uniform_size: self.uniform_size,
            pack_uniform: self.pack_uniform,
            requires_texture_param: self.requires_texture_param,
            vertex_slang: self.vertex_slang,
            compute_slang: self.compute_slang,
            compute_dispatch: self.compute_dispatch,
            custom_render: self.custom_render,
            calc_roi: self.calc_roi,
            is_need_render_frame: self.is_need_render_frame,
            audio: self.audio,
            placement: self.placement,
            on_property_edited: self.on_property_edited,
            on_property_restored: self.on_property_restored,
            poll_writeback: self.poll_writeback,
            setup_accelerator: self.setup_accelerator,
        }
    }
}

/// Borrowed effect parameter values received by an ABI callback.
#[derive(Clone, Copy)]
pub struct EffectParams<'a>(&'a [f32]);

impl<'a> EffectParams<'a> {
    /// Creates a borrowed view over callback parameters.
    ///
    /// # Safety
    /// For nonzero `count`, `ptr` must address `count` initialized `f32` values
    /// that remain valid for the returned borrow.
    #[must_use]
    pub const unsafe fn from_raw(ptr: *const f32, count: u32) -> Option<Self> {
        if count == 0 {
            return Some(Self(&[]));
        }
        if ptr.is_null() {
            return None;
        }
        Some(Self(unsafe {
            core::slice::from_raw_parts(ptr, count as usize)
        }))
    }
    #[must_use]
    pub const fn as_slice(self) -> &'a [f32] {
        self.0
    }
    #[must_use]
    pub fn get(self, index: usize) -> Option<f32> {
        self.0.get(index).copied()
    }
    #[must_use]
    pub const fn len(self) -> usize {
        self.0.len()
    }
    #[must_use]
    pub const fn is_empty(self) -> bool {
        self.0.is_empty()
    }
}

impl core::ops::Deref for EffectParams<'_> {
    type Target = [f32];
    fn deref(&self) -> &Self::Target {
        self.0
    }
}

/// Nonzero status returned by a host GPU resource operation.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RenderError {
    Host(u32),
    InvalidDimensions,
    InvalidPitch { minimum: u32, provided: u32 },
    BufferTooSmall { required: usize, provided: usize },
    SizeOverflow,
    TooManyResources,
}

/// Lifetime-bound safe access to render operations provided to a custom effect callback.
/// Construct this only while the host render context is valid.
#[derive(Clone, Copy)]
pub struct EffectRenderApi<'a>(&'a EffectRenderContext);

impl<'a> EffectRenderApi<'a> {
    /// # Safety
    /// `ctx` must point to a fully initialized context that remains valid for `'a`.
    pub unsafe fn from_raw(ctx: *const EffectRenderContext) -> Option<Self> {
        unsafe { ctx.as_ref() }.map(Self)
    }

    #[must_use]
    pub fn cache(self) -> Option<EffectCache<'a>> {
        let handle = unsafe { self.0.cache.as_ref() }?;
        Some(EffectCache {
            handle,
            identifier: self.0.cache_identifier,
        })
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn exec_pixelshader(
        self,
        data: &[u8],
        target: ResourceRef,
        resources: &[ResourceRef],
        constants: &[u8],
    ) -> Result<(), RenderError> {
        let resource_count =
            u32::try_from(resources.len()).map_err(|_| RenderError::TooManyResources)?;
        let status = unsafe {
            (self.0.exec_pixelshader)(
                data.as_ptr(),
                data.len(),
                target,
                resources.as_ptr(),
                resource_count,
                constants.as_ptr(),
                constants.len(),
            )
        };
        if status == 0 {
            Ok(())
        } else {
            Err(RenderError::Host(status))
        }
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn exec_computeshader(
        self,
        data: &[u8],
        targets: &[ResourceRef],
        resources: &[ResourceRef],
        constants: &[u8],
        dispatch: ComputeDispatch,
    ) -> Result<(), RenderError> {
        let target_count =
            u32::try_from(targets.len()).map_err(|_| RenderError::TooManyResources)?;
        let resource_count =
            u32::try_from(resources.len()).map_err(|_| RenderError::TooManyResources)?;
        let status = unsafe {
            (self.0.exec_computeshader)(
                data.as_ptr(),
                data.len(),
                targets.as_ptr(),
                target_count,
                resources.as_ptr(),
                resource_count,
                constants.as_ptr(),
                constants.len(),
                dispatch,
            )
        };
        if status == 0 {
            Ok(())
        } else {
            Err(RenderError::Host(status))
        }
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn resource_size(self, resource: ResourceRef) -> Result<[u32; 2], RenderError> {
        let (mut width, mut height) = (0, 0);
        let status =
            unsafe { (self.0.get_resource_size)(resource, &raw mut width, &raw mut height) };
        if status == 0 {
            Ok([width, height])
        } else {
            Err(RenderError::Host(status))
        }
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn get_resource_data(
        self,
        resource: ResourceRef,
        buffer: &mut [u8],
        width: u32,
        height: u32,
        pitch: u32,
    ) -> Result<(), RenderError> {
        validate_buffer_len(buffer.len(), width, height, pitch)?;
        let status = unsafe {
            (self.0.get_resource_data)(resource, buffer.as_mut_ptr(), width, height, pitch)
        };
        if status == 0 {
            Ok(())
        } else {
            Err(RenderError::Host(status))
        }
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn set_resource_data(
        self,
        resource: ResourceRef,
        buffer: &[u8],
        width: u32,
        height: u32,
        pitch: u32,
    ) -> Result<(), RenderError> {
        validate_buffer_len(buffer.len(), width, height, pitch)?;
        let status =
            unsafe { (self.0.set_resource_data)(resource, buffer.as_ptr(), width, height, pitch) };
        if status == 0 {
            Ok(())
        } else {
            Err(RenderError::Host(status))
        }
    }

    /// # Errors
    ///
    /// ホストが操作を実行できない場合。
    pub fn release_resource(self, resource: ResourceRef) -> Result<(), RenderError> {
        let status = unsafe { (self.0.release_resource)(resource) };
        if status == 0 {
            Ok(())
        } else {
            Err(RenderError::Host(status))
        }
    }
}

fn validate_buffer_len(len: usize, width: u32, height: u32, pitch: u32) -> Result<(), RenderError> {
    if width == 0 || height == 0 {
        return Err(RenderError::InvalidDimensions);
    }
    let minimum_pitch = width.checked_mul(4).ok_or(RenderError::SizeOverflow)?;
    if pitch < minimum_pitch {
        return Err(RenderError::InvalidPitch {
            minimum: minimum_pitch,
            provided: pitch,
        });
    }
    let required = (height as usize)
        .checked_mul(pitch as usize)
        .ok_or(RenderError::SizeOverflow)?;
    if len < required {
        Err(RenderError::BufferTooSmall {
            required,
            provided: len,
        })
    } else {
        Ok(())
    }
}

/// Namespace-aware VRAM image cache access for one effect instance.
#[derive(Clone, Copy)]
pub struct EffectCache<'a> {
    handle: &'a CacheHandle,
    identifier: *const (),
}

impl EffectCache<'_> {
    #[must_use]
    pub fn get_image(&self, name: &str) -> CacheImageRef {
        unsafe { (self.handle.get_image)(self.identifier, borrowed_str_ref(name)) }
    }
    #[must_use]
    pub fn create_image(&self, name: &str, width: u32, height: u32) -> CacheImageRef {
        unsafe {
            (self.handle.create_image)(self.identifier, borrowed_str_ref(name), width, height)
        }
    }
    pub fn clear_image(&self, name: &str) {
        unsafe { (self.handle.clear_image)(self.identifier, borrowed_str_ref(name)) }
    }
}

const fn borrowed_str_ref(value: &str) -> StrRef {
    StrRef {
        ptr: value.as_ptr(),
        len: value.len(),
    }
}
