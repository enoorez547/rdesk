
target("sysinfo")
    add_rules("runtimes")
    set_kind("binary")
    add_files("src/*.cpp")
    add_deps("common")
    add_syslinks("advapi32", "dxgi")
