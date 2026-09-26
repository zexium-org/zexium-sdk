use neoutl_sdk::prelude::*;
use std::sync::OnceLock;

static GROUPS: &[PropertyGroup] = &[];
static META: ObjectMeta = ObjectMetaBuilder::new(
    "com.example.shape",
    "Example Shape",
    Dimensionality::TwoD,
    GROUPS,
)
.build();
static SHADER: &[u8] =
    b"@vertex fn vs_main() -> @builtin(position) vec4<f32> { return vec4<f32>(0.0); }";
static VTABLE: OnceLock<ObjectVTable> = OnceLock::new();

unsafe extern "C" fn meta() -> *const ObjectMeta {
    &raw const META
}
unsafe extern "C" fn vertex_count() -> u32 {
    3
}
unsafe extern "C" fn wgsl() -> WgslSource {
    ffi_slice(SHADER)
}
unsafe extern "C" fn render(ctx: *const RenderContext) {
    if let Some(ctx) = unsafe { ctx.as_ref() } {
        let view = unsafe { ObjectRenderContext::from_raw(ctx) };
        let _opacity = view.opacity();
    }
}
fn vtable() -> *const ObjectVTable {
    VTABLE.get_or_init(|| ObjectVTableBuilder::new(meta, vertex_count, wgsl, render).build())
}
neoutl_sdk::export_object!(vtable);

fn main() {}
