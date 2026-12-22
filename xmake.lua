-- include subprojects
includes("lib/commonlibf4")
includes("lib/hxefcore")

-- A Linux host builds the Windows DLL through the contrib/linux-cross
-- submodule, which a Windows build never reads.
if is_host("linux") then
    includes("contrib/linux-cross")
end

-- set project constants
set_project("NativeEquipmentCondition")
set_version("2.1.2")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")

-- add common rules
add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

-- NEC.ini is read through CommonLibF4's INI support, off unless asked for.
set_config("commonlib_ini", true)

-- The folder that holds README.txt, NEC_Papyrus_API.txt, LICENSE and
-- EXCEPTIONS, in every archive and in what a build deploys, from the mod's
-- root. The deploy and xmake release read it as target:values("nec.docs").
local DOCS = "F4SE/Plugins/NEC/Docs"

-- The folder that holds NEC.ini, the player's NEC_custom.ini and MCM_Presets,
-- in every archive and in what a build deploys, from the mod's root. The
-- deploy and xmake release read it as target:values("nec.config").
local CONFIG = "F4SE/Plugins/NEC/Config"

-- The name F4SE knows the plugin by, which the MCM page's buttons call it
-- by. config.json's join reads it as target:values("nec.plugin").
local PLUGIN = "Native Equipment Condition"

-- Copies the plugin into a folder after every build, for example a Mod
-- Organizer 2 mod, into F4SE/Plugins, F4SE/Plugins/NEC/Config,
-- F4SE/Plugins/NEC/Translations and MCM/Config/NEC. Off unless set, and
-- remembered once configured:
--
--     xmake f --deploy_dir="C:/MO2/mods/Native Equipment Condition"
--
option("deploy_dir")
    set_default("")
    set_showmenu(true)
    set_description("Copy the plugin into <deploy_dir>/F4SE/Plugins and <deploy_dir>/MCM/Config/NEC after every build")
option_end()

-- Every build that changes NEC.psc compiles NEC.pex with the Creation Kit's
-- Papyrus compiler, under wine on Linux, see xmake/papyrus.lua. The game
-- folder and F4SE's script sources are found where Steam and F4SE put them,
-- or where these say:
--
--     xmake f --game_dir="C:/Steam/steamapps/common/Fallout 4" --f4se_scripts="C:/MO2/mods/F4SE/Scripts/Source"
--
option("game_dir")
    set_default("")
    set_showmenu(true)
    set_description("The Fallout 4 folder that holds Papyrus Compiler/PapyrusCompiler.exe and Data/Scripts/Source/Base/Base.zip")
option_end()

option("f4se_scripts")
    set_default("")
    set_showmenu(true)
    set_description("The folder that holds F4SE's F4SE.psc and ScriptObject.psc")
option_end()

-- define targets
-- The target name is the DLL name, so this builds NEC.dll.
target("NEC")
    -- old_gen adds the F4SEPlugin_Query export F4SE 0.6.x asks on 1.10.163.
    add_rules("commonlibf4.plugin", {
        name = PLUGIN,
        author = "hxef",
        description = "Equipment condition for Fallout 4",
        options = { old_gen = true }
    })

    -- Hxef Core, lib/hxefcore, the code the plugins of hxef share.
    add_deps("hxefcore")

    -- Every file under src, with includes written from src. legacy/ is never
    -- built.
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")

    -- The sources are UTF-8, and so is the English compiled in from en.ini.
    -- Without this MSVC reads them in the machine's code page and any letter
    -- past ASCII comes out wrong.
    add_cxflags("/utf-8", { tools = { "cl", "clang_cl" } })

    -- Core/Text/Keys.h and NEC.psc are written into the generated folder
    -- first. Keys.h comes from publish/Translations/en.ini, and the language
    -- files NEC ships, 1 per language with its lines and Hxef Core's, go into
    -- Translations there, see lib/hxefcore/xmake/texts.lua. The MCM page's
    -- config.json and NEC.ini are written there too, from
    -- publish/MCM/Config/NEC and publish with Hxef Core's rows and lines in
    -- place of their @hxef lines. NEC.psc gets the version as 1 number, such
    -- as 10901 for 1.9.1, in what GetScriptVersion returns, from
    -- lib/hxefcore/xmake/version.lua. Its comments never name the version,
    -- since they are the API's document, see xmake/apidoc.lua.
    add_configfiles("publish/Scripts/Source/User/NEC.psc.in", { prefixdir = "papyrus" })
    on_config(function (target)
        target:add("includedirs", target:autogendir())
        target:add("installfiles", path.join(target:autogendir(), "Translations", "*.ini"), { prefixdir = "F4SE/Plugins/NEC/Translations" })
        target:add("installfiles", path.join(target:autogendir(), "MCM", "config.json"), { prefixdir = "MCM/Config/NEC" })
        target:add("installfiles", path.join(target:autogendir(), "Config", "NEC.ini"), { prefixdir = CONFIG })
        import("version", { rootdir = path.join(os.projectdir(), "lib", "hxefcore", "xmake") })
        for name, value in pairs(version.configvars(target:version(), "NEC")) do
            target:set("configvar", name, value)
        end
    end)
    before_build(function (target)
        import("texts", { rootdir = path.join(os.projectdir(), "lib", "hxefcore", "xmake") })
        texts.build(target:autogendir(), {
            folder = path.join(os.projectdir(), "publish", "Translations"),
            header = "Core/Text/Keys.h",
            namespace = "Text",
            table = "kPlugin",
            prefix = "",
            sources = path.join(os.projectdir(), "src"),
            owner = "NEC.dll",
            -- Hxef Core's Preset rows find a shipped preset's line by its
            -- file name, PRESET_ABOUT_NEW_VEGAS for NEC_New_Vegas.ini.
            presets = { prefix = "NEC_", folder = path.join(os.projectdir(), "publish", "MCM_Presets") },
        })
        texts.join_all({ name = "NEC", plugin = target:values("nec.plugin"), presets = true }, {
            translations = path.join(target:autogendir(), "Translations"),
            config = path.join(target:autogendir(), "MCM"),
            ini = path.join(target:autogendir(), "Config"),
        })
    end)

    -- NEC.ini ships in CONFIG and the MCM page's config.json in the folder
    -- MCM reads, both from the generated folder, and the language files in
    -- NEC/Translations from there too, see on_config. The presets NEC ships
    -- go in CONFIG/MCM_Presets, README.txt and
    -- NEC_Papyrus_API.txt in DOCS, the vanilla fridge list in NEC/Fridge, and
    -- an example file in NEC/Exclude, NEC/Food, NEC/Fridge, NEC/Traders and
    -- NEC/Wear, all
    -- kept in publish with the rest of what the archive carries. LICENSE, the
    -- GPL 3.0, and CommonLibF4's EXCEPTIONS to it go in DOCS too, since the
    -- GPL asks for its text beside every copy of the DLL.
    -- NEC_custom.ini is the player's own, and NEC makes it in CONFIG and writes
    -- a key there only when the MCM page changes it. No Custom folder ships in
    -- CONFIG/MCM_Presets, since NEC makes it for what the player changes or
    -- saves there.
    add_installfiles("publish/README.txt", { prefixdir = DOCS })
    add_installfiles("publish/NEC_Papyrus_API.txt", { prefixdir = DOCS })
    add_installfiles("LICENSE", { prefixdir = DOCS })
    add_installfiles("lib/commonlibf4/EXCEPTIONS", { prefixdir = DOCS })
    set_values("nec.docs", DOCS)
    set_values("nec.config", CONFIG)
    set_values("nec.plugin", PLUGIN)
    add_installfiles("publish/Exclude/*.ini", { prefixdir = "F4SE/Plugins/NEC/Exclude" })
    add_installfiles("publish/Food/*.ini", { prefixdir = "F4SE/Plugins/NEC/Food" })
    add_installfiles("publish/Fridge/*.ini", { prefixdir = "F4SE/Plugins/NEC/Fridge" })
    add_installfiles("publish/Traders/*.ini", { prefixdir = "F4SE/Plugins/NEC/Traders" })
    add_installfiles("publish/Wear/*.ini", { prefixdir = "F4SE/Plugins/NEC/Wear" })
    add_installfiles("publish/MCM_Presets/*.ini", { prefixdir = CONFIG .. "/MCM_Presets" })

    -- What the DLL is made from, for the record each build writes beside it
    -- and xmake release checks, see lib/hxefcore/xmake/sources.lua: the files,
    -- from the project's root, and the paths whose git state the record names.
    -- en.ini counts, since its English is compiled in, and NEC.psc.in, which
    -- NEC.pex is built from beside it.
    set_values("nec.sources", "xmake.lua", "xmake/*.lua", "publish/Translations/en.ini",
        "publish/Scripts/Source/User/NEC.psc.in", "src/**", "lib/commonlibf4/xmake.lua", "lib/commonlibf4/include/**",
        "lib/commonlibf4/src/**", "lib/commonlibf4/lib/**", "lib/hxefcore/xmake.lua", "lib/hxefcore/xmake/*.lua",
        "lib/hxefcore/lang/en.ini", "lib/hxefcore/include/**", "lib/hxefcore/src/**")
    set_values("nec.git", "xmake.lua", "xmake", "publish/Translations/en.ini", "publish/Scripts/Source/User/NEC.psc.in",
        "src", "lib/commonlibf4", "lib/hxefcore")

    -- Records what the DLL was built from for xmake release, see
    -- lib/hxefcore/xmake/sources.lua, compiles NEC.pex, see xmake/papyrus.lua,
    -- then deploys when deploy_dir is set, see lib/hxefcore/xmake/deploy.lua.
    after_build(function (target)
        local xmakedir = path.join(os.projectdir(), "lib", "hxefcore", "xmake")
        import("sources", { rootdir = xmakedir })
        sources.write(target:targetfile(), { files = target:values("nec.sources"), git = target:values("nec.git") })
        import("papyrus", { rootdir = path.join(os.projectdir(), "xmake") })
        local pex = papyrus.build(target)

        local dir = get_config("deploy_dir")
        if not dir or dir == "" then
            return
        end
        import("deploy", { rootdir = xmakedir })
        local plugins = path.join(dir, "F4SE", "Plugins")
        local mcm = path.join(dir, "MCM", "Config", "NEC")
        local docs = path.join(dir, target:values("nec.docs"))
        local config = path.join(dir, target:values("nec.config"))
        local publish = path.join(os.projectdir(), "publish")
        local files = {
            { target:targetfile(), plugins },
            { target:symbolfile(), plugins },
            { path.join(target:autogendir(), "Config", "NEC.ini"), config },
            { path.join(publish, "README.txt"), docs },
            { path.join(publish, "NEC_Papyrus_API.txt"), docs },
            { path.join(os.projectdir(), "LICENSE"), docs },
            { path.join(os.projectdir(), "lib", "commonlibf4", "EXCEPTIONS"), docs },
            { path.join(target:autogendir(), "MCM", "config.json"), mcm },
        }
        for _, file in ipairs(os.files(path.join(target:autogendir(), "Translations", "*.ini"))) do
            table.insert(files, { file, path.join(plugins, "NEC", "Translations") })
        end
        for _, folder in ipairs({ "Exclude", "Food", "Fridge", "Traders", "Wear" }) do
            for _, file in ipairs(os.files(path.join(publish, folder, "*.ini"))) do
                table.insert(files, { file, path.join(plugins, "NEC", folder) })
            end
        end
        table.join2(files, deploy.presets(config))
        if pex then
            table.insert(files, { pex, path.join(dir, "Scripts") })
        end
        deploy.copy(dir, files)
    end)

-- Packs build/NativeEquipmentCondition-<version>.zip, for any site, from the
-- last build. The archive holds F4SE/Plugins with NEC.dll and NEC.pdb,
-- the Config folder (CONFIG at the top) with NEC.ini and the presets in
-- MCM_Presets, F4SE/Plugins/NEC/Translations with the 12 language files,
-- the Docs folder (DOCS at the top) with README.txt, NEC_Papyrus_API.txt,
-- LICENSE and EXCEPTIONS,
-- F4SE/Plugins/NEC/Fridge with the vanilla fridge list, an example file in
-- F4SE/Plugins/NEC/Exclude, NEC/Food, NEC/Fridge, NEC/Traders and NEC/Wear,
-- MCM/Config/NEC with the MCM page's config.json, Scripts with NEC.pex and
-- Scripts/Source/User with NEC.psc, and nothing at the root, so Mod
-- Organizer 2 installs it as it is. The PDB lets a player's crash log name the
-- file and line in NEC.dll.
-- It stops before packing on any fault of a language file, which a plain build
-- only warns about, and when the API document differs from what xmake apidoc
-- writes.
--
-- It never builds. It ships the DLL, PDB and NEC.pex the last build made, byte
-- for byte, and stops when they are missing or a file the DLL is made from
-- differs from the one the build read, naming each such file, so build first.
-- A DLL built before the build record existed is judged by file times
-- instead. --lastbuild packs them anyway, for a change that never reaches the
-- DLL, like a comment or this task.
--
-- With --nexus it packs build/nexusmods/NativeEquipmentCondition-<version>.zip
-- instead, with the same files. It also checks this version's file
-- description and changelog in publish/nexusmods and prints both, ready to
-- paste into the upload form.
-- --outputdir writes the zip into another folder, so a second pack leaves the
-- one in build alone.
--
--     xmake release
--     xmake release --nexus
--     xmake release --nexus --outputdir=../spare
--
task("release")
    set_category("plugin")
    set_menu({
        usage = "xmake release [--nexus] [--lastbuild] [--outputdir=DIR]",
        description = "Pack the release archive from the last build",
        options = {
            { nil, "nexus", "k", nil, "Pack it for Nexus Mods and check the texts in publish/nexusmods" },
            { nil, "lastbuild", "k", nil, "Pack the last build even when a source changed after it" },
            { nil, "outputdir", "kv", nil, "Write the zip into this folder instead of build or build/nexusmods" },
        },
    })
    on_run(function ()
        import("core.base.option")
        import("core.project.config")
        import("core.project.project")

        config.load()
        if config.mode() ~= "releasedbg" then
            raise("release packs the optimized build, run xmake f -m releasedbg first")
        end
        local version = project.version()
        local nexus = option.get("nexus")
        local hxef = path.join(os.projectdir(), "lib", "hxefcore")
        import("release", { rootdir = path.join(hxef, "xmake") })
        import("texts", { rootdir = path.join(hxef, "xmake") })

        -- Checked first, so a text to fix stops the release early.
        local description, changelog
        if nexus then
            description, changelog = release.nexus(version)
        end

        -- NEC's language files with its presets' lines, then the library's,
        -- and the API document against what xmake apidoc writes.
        release.texts({ owner = "NEC.dll", presets = true })
        import("apidoc", { rootdir = path.join(os.projectdir(), "xmake") })
        apidoc.check()

        local target = project.target("NEC")
        local recorded = { files = target:values("nec.sources"), git = target:values("nec.git") }
        local dll, pdb = release.last_build(target, recorded, option.get("lastbuild"))
        import("papyrus", { rootdir = path.join(os.projectdir(), "xmake") })
        local pex, psc = papyrus.built(target)

        local stage = release.stage()
        local plugins = path.join(stage, "F4SE", "Plugins")
        local mcm = path.join(stage, "MCM", "Config", "NEC")
        local docs = path.join(stage, target:values("nec.docs"))
        local settings = path.join(stage, target:values("nec.config"))
        os.mkdir(plugins)
        os.mkdir(docs)
        os.cp(dll, plugins)
        os.cp(pdb, plugins)
        release.presets(settings)
        os.cp(path.join(os.projectdir(), "publish", "README.txt"), docs)
        os.cp(path.join(os.projectdir(), "publish", "NEC_Papyrus_API.txt"), docs)
        os.cp(path.join(os.projectdir(), "LICENSE"), docs)
        os.cp(path.join(os.projectdir(), "lib", "commonlibf4", "EXCEPTIONS"), docs)
        -- Joined fresh from the sources by the same function the build uses
        -- for the generated folder, since the record of the last build does
        -- not cover the translations, config.json or NEC.ini, and a later
        -- edit would ship stale.
        texts.join_all({ name = "NEC", plugin = target:values("nec.plugin"), presets = true },
            { translations = path.join(plugins, "NEC", "Translations"), config = mcm, ini = settings })
        for _, folder in ipairs({ "Exclude", "Food", "Fridge", "Traders", "Wear" }) do
            os.mkdir(path.join(plugins, "NEC", folder))
            os.cp(path.join(os.projectdir(), "publish", folder, "*.ini"), path.join(plugins, "NEC", folder))
        end
        os.mkdir(path.join(stage, "Scripts", "Source", "User"))
        os.cp(pex, path.join(stage, "Scripts"))
        os.cp(psc, path.join(stage, "Scripts", "Source", "User"))

        local into = option.get("outputdir")
        if not into then
            into = nexus and path.join(config.builddir(), "nexusmods") or config.builddir()
        end
        release.pack(path.absolute(path.join(into, "NativeEquipmentCondition-" .. version .. ".zip")), stage, { "F4SE", "MCM", "Scripts" })

        if nexus then
            release.print_nexus(description, changelog)
        end
    end)
task_end()

-- Writes the Papyrus API's document from the comments of NEC.psc.in into
-- publish/NEC_Papyrus_API.txt and publish/nexusmods/article_api.bbcode, see
-- xmake/apidoc.lua. Commit both with the change to NEC.psc.in or to the
-- feature rows of src/Features.cpp, since xmake release stops when either
-- differs from what this writes. Neither names the version, so a release
-- that leaves the API alone leaves both as they are.
--
--     xmake apidoc
--
task("apidoc")
    set_category("plugin")
    set_menu({
        usage = "xmake apidoc",
        description = "Write the Papyrus API's document from NEC.psc.in",
        options = {},
    })
    on_run(function ()
        import("apidoc", { rootdir = path.join(os.projectdir(), "xmake") })
        apidoc.write()
    end)
task_end()
