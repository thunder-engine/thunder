import qbs

Project {
    id: shadergraph
    property stringList srcFiles: [
        "*.cpp",
        "converter/*.cpp",
        "converter/functions/*.cpp",
        "editor/**/*.cpp",
        "editor/**/*.ui",
        "*.qrc",
        "*.trc",
        "generated/*.cpp",
        "*.h",
        "converter/**/*.h",
        "editor/**/*.h"
    ]

    property stringList incPaths: [
        "converter",
        "editor",
        "../../../engine/includes",
        "../../../engine/includes/components",
        "../../../engine/includes/resources",
        "../../../editor/includes",
        "../../../thirdparty/next/inc",
        "../../../thirdparty/next/inc/math",
        "../../../thirdparty/next/inc/core",
        "../../../thirdparty/spirvcross/src",
        "../../../thirdparty/pugixml/src",
        "../../../thirdparty/glsl",
        "../../../modules/editor/grapheditor/editor",
        "../../../modules/uikit/includes",
        "../../../modules/uikit/includes/components",
        "../../../modules/uikit/includes/resources",
        "../../../editor/src"
    ]

    DynamicLibrary {
        name: "shadergraph"
        condition: shadergraph.desktop
        files: shadergraph.srcFiles
        Depends { name: "cpp" }
        Depends { name: "bundle" }
        Depends { name: "next-editor" }
        Depends { name: "engine-editor" }
        Depends { name: "glsl" }
        Depends { name: "spirvcross" }
        Depends { name: "graph-editor" }
        Depends { name: "uikit-editor" }
        Depends { name: "editor" }
        Depends { name: "Qt"; submodules: ["core", "gui", "widgets"]; }
        bundle.isBundle: false

        cpp.defines: {
            var result = shadergraph.defines
            result.push("SHARED_DEFINE")
            return result
        }
        cpp.includePaths: shadergraph.incPaths
        cpp.cxxLanguageVersion: shadergraph.languageVersion
        cpp.cxxStandardLibrary: shadergraph.standardLibrary
        cpp.minimumMacosVersion: shadergraph.osxVersion

        Properties {
            condition: qbs.targetOS.contains("linux")
            cpp.rpaths: "$ORIGIN/../../lib"
        }

        Properties {
            condition: qbs.targetOS.contains("darwin")
            cpp.sonamePrefix: "@executable_path/plugins"
        }

        Group {
            name: "Install Plugin"
            fileTagsFilter: ["dynamiclibrary", "dynamiclibrary_import"]
            qbs.install: true
            qbs.installDir: shadergraph.PLUGINS_PATH
            qbs.installPrefix: shadergraph.PREFIX
        }
    }
}
