fn main() {
    let mut r = winresource::WindowsResource::new();
    r.set("ProductName", "Sandbox Mode").set("FileDescription", "Sandbox Mode Setup").set("CompanyName", "Mickstad").set("LegalCopyright", "Mickstad, MIT licence");
    if let Err(e) = r.compile() {
        println!("cargo:warning=no version information: {e}");
    }
}
