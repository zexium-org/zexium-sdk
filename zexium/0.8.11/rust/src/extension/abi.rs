pub const EXTENSION_ENTRY_SYMBOL: &[u8] = b"zexium_extension_create\0";

pub type ExtensionCreateFn = fn() -> Box<dyn crate::extension::ExtensionPlugin>;
