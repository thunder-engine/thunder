import qbs

Project {
    id: texturetools
    property stringList srcFiles: [
        "*.cpp",
        "generated/*.cpp",
        "converter/*.cpp",
        "converter/*.h",
        "editor/**/*.cpp",
        "editor/**/*.h",
        "editor/**/*.ui",
        "*.qrc",
        "*.h"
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
        "../../../thirdparty/stb",
        "../../../thirdparty/basisu",
        "../../../modules/uikit/includes",
        "../../../modules/uikit/includes/components",
        "../../../modules/uikit/includes/resources"
    ]

    DynamicLibrary {
        name: "texturetools"
        condition: texturetools.desktop
        files: texturetools.srcFiles
        Depends { name: "cpp" }
        Depends { name: "bundle" }
        Depends { name: "next-editor" }
        Depends { name: "engine-editor" }
        Depends { name: "basisu" }
        Depends { name: "editor" }
        Depends { name: "uikit-editor" }
        Depends { name: "Qt"; submodules: ["core", "gui", "widgets"]; }
        bundle.isBundle: false

        cpp.defines: ["SHARED_DEFINE"]
        cpp.includePaths: texturetools.incPaths
        cpp.cxxLanguageVersion: texturetools.languageVersion
        cpp.cxxStandardLibrary: texturetools.standardLibrary
        cpp.minimumMacosVersion: texturetools.osxVersion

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
            qbs.installDir: texturetools.PLUGINS_PATH
            qbs.installPrefix: texturetools.PREFIX
        }
    }
}
