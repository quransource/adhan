fn main() {
    println!("cargo:rerun-if-changed=engine/solar.c");
    println!("cargo:rerun-if-changed=engine/include/qsa_solar.h");
    cc::Build::new()
        .file("engine/solar.c")
        .include("engine/include")
        .compile("qsa_solar");
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux") {
        println!("cargo:rustc-link-lib=m");
    }
}
