use neoutl_sdk::prelude::*;

#[derive(Default)]
struct ExampleExtension;

impl ExtensionPlugin for ExampleExtension {
    fn metadata(&self) -> ExtensionMetadata {
        ExtensionMetadata::new("com.example.extension", "Example Extension")
    }
    fn init(&mut self, _ctx: &mut ExtensionContext) -> Result<(), String> {
        Ok(())
    }
}

neoutl_sdk::export_extension!(ExampleExtension);
fn main() {}
