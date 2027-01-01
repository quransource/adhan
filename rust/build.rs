fn main() {
    println!("cargo:rerun-if-changed=engine/solar.c");
    println!("cargo:rerun-if-changed=engine/presets.inc");
    println!("cargo:rerun-if-changed=engine/include/qsa_solar.h");
    cc::Build::new()
        .file("engine/solar.c")
        .include("engine/include")
        .compile("qsa_solar");
    println!("cargo:rerun-if-changed=engine/sky.c");
    println!("cargo:rerun-if-changed=engine/include/qsa_astronomy.h");
    println!("cargo:rerun-if-changed=engine/astronomy");
    cc::Build::new()
        .file("engine/sky.c")
        .include("engine/include")
        .compile("qsa_sky");
    cc::Build::new()
        .file("engine/astronomy/astronomy.c")
        .warnings(false)
        .compile("qsa_astronomy");
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux") {
        println!("cargo:rustc-link-lib=m");
    }
}
