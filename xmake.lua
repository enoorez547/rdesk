set_project("rdesk")
set_version("0.1.0")
set_description("远程桌面")

set_languages("c++20")
set_encodings("utf-8")
add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", { outputdir = get_config("builddir") or "build" })


set_warnings("all")

option("demos", {default = true, description = "Enable Demos"})

rule("runtimes")
    on_load(function (target)
        if not target:get("runtimes") then
            target:set("runtimes", is_mode("debug") and "MTd" or "MT")
        end
    end)
rule_end()


-- 是否编译demo
if has_config("demos") then
    includes("demos")
end
