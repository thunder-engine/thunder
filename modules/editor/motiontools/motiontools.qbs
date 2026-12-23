import qbs

Project {
    id: motiontools
    property stringList srcFiles: [
        "*.cpp",
        "*.h",
        "*.qrc",
        "generated/*.cpp",
        "converter/*.cpp",
        "converter/*.h",
        "editor/actions/*.cpp",
        "editor/actions/*.h",
        "editor/editor/*.cpp",
        "editor/editor/*.h",
        "editor/property/*.cpp",
        "editor/property/*.h",
        "editor/gadget/*.cpp",
        "editor/gadget/*.h",
        "editor/gadget/widgets/*.cpp",
        "editor/gadget/widgets/*.h"
    ]

    property stringList incPaths: [
        "converter",
        "../grapheditor/editor",
        "../../uikit/includes",
        "../../uikit/includes/components",
        "../../uikit/includes/resources",
        "../../../engine/includes",
        "../../../engine/includes/components",
        "../../../engine/includes/resources",
        "../../../editor/includes",
        "../../../thirdparty/next/inc",
        "../../../thirdparty/next/inc/math",
        "../../../thirdparty/next/inc/core",
        "../../../thirdparty/next/inc/anim",
        "../../../thirdparty/next/inc/os",
        "../../../thirdparty/pugixml/src"
    ]

    DynamicLibrary {
        name: "motiontools"
        condition: motiontools.desktop
        files: srcFiles
        Depends { name: "cpp" }
        Depends { name: "bundle" }
        Depends { name: "next-editor" }
        Depends { name: "engine-editor" }
        Depends { name: "graph-editor" }
        Depends { name: "uikit-editor" }
        Depends { name: "editor" }
        bundle.isBundle: false

        cpp.defines: {
            var result = motiontools.defines
            result.push("SHARED_DEFINE")
            return result
        }
        cpp.includePaths: motiontools.incPaths
        cpp.cxxLanguageVersion: motiontools.languageVersion
        cpp.cxxStandardLibrary: motiontools.standardLibrary
        cpp.minimumMacosVersion: motiontools.osxVersion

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
            qbs.installDir: motiontools.PLUGINS_PATH
            qbs.installPrefix: motiontools.PREFIX
        }
    }
}
