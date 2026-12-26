import qbs

Project {
    id: editor
    property stringList srcFiles: [
        "src/**/*.cpp",
        "src/*.h",
        "editor.trc",
        "generated/*.cpp"
    ]

    property stringList incPaths: [
        "../",
        "includes",
        "includes/editor",
        "../engine/includes",
        "../engine/includes/components",
        "../engine/includes/resources",
        "../modules/uikit/includes",
        "../modules/uikit/includes/components",
        "../modules/uikit/includes/resources",
        "../thirdparty/next/inc",
        "../thirdparty/next/inc/math",
        "../thirdparty/next/inc/core",
        "../thirdparty/next/inc/anim",
        "../thirdparty/next/inc/os",
        "../thirdparty/assimp/include",
        "../thirdparty/pugixml/src",
        "../thirdparty/spirvcross/src",
        "../thirdparty/glsl",
        "../thirdparty/ssl/include",
        "src/utils"
    ]

    DynamicLibrary {
        name: "editor"
        condition: editor.desktop
        files: editor.srcFiles
        Depends { name: "cpp" }
        Depends { name: "bundle" }
        Depends { name: "assimp" }
        Depends { name: "next-editor" }
        Depends { name: "engine-editor" }
        Depends { name: "uikit-editor" }
        Depends { name: "zlib-editor" }
        Depends { name: "glsl" }
        Depends { name: "spirvcross" }
        bundle.isBundle: false

        cpp.defines: {
            var result = editor.defines
            result.push("SHARED_DEFINE")
            result.push("EDITOR_LIBRARY")
            return result
        }
        cpp.includePaths: editor.incPaths
        cpp.libraryPaths: {
            var paths = []
            if (qbs.targetOS.contains("windows")) {
                paths.push("../thirdparty/ssl/lib")
            }
            return paths
        }
        cpp.dynamicLibraries: [ "ssl", "crypto" ]
        cpp.cxxLanguageVersion: editor.languageVersion
        cpp.cxxStandardLibrary: editor.standardLibrary
        cpp.minimumMacosVersion: editor.osxVersion

        Properties {
            condition: qbs.targetOS.contains("linux")
            cpp.rpaths: "$ORIGIN/../lib"
        }

        Properties {
            condition: qbs.targetOS.contains("windows")
            cpp.dynamicLibraries: outer.concat([
                "Shell32", "Ws2_32", "Crypt32", "Advapi32", "User32", "Comctl32", "Ole32", "Uuid"
            ])
            cpp.libraryPaths: [ "../thirdparty/ssl/lib" ]
        }

        Properties {
            condition: qbs.targetOS.contains("darwin")
            cpp.sonamePrefix: "@executable_path"
            cpp.objcxxFlags: outer.concat(["-fblocks"])
            cpp.dynamicLibraries: outer.concat(["objc"])
            cpp.libraryPaths: [ "/opt/homebrew/opt/openssl/lib" ]
            cpp.weakFrameworks: ["Foundation", "AppKit"]
        }

        Properties {
            condition: qbs.targetOS.contains("darwin")
            cpp.weakFrameworks: ["IOKit"]
            cpp.sonamePrefix: "@executable_path"
            cpp.files: outer.concat([
                "src/*.m"
            ])
        }

        Group {
            name: "Install Dynamic Editor"
            fileTagsFilter: ["dynamiclibrary", "dynamiclibrary_import"]
            qbs.install: true
            qbs.installDir: editor.LIB_PATH
            qbs.installPrefix: editor.PREFIX
        }

        Group {
            name: "Editor includes"
            prefix: "includes/"
            files: [
                "editor.h",
                "editor/*.h"
            ]
            qbs.install: true
            qbs.installDir: editor.INC_PATH + "/editor"
            qbs.installPrefix: editor.PREFIX
        }

        Group {
            name: "Viewport Editor includes"
            prefix: "includes/viewport"
            files: [
                "**/*.h"
            ]
            qbs.install: true
            qbs.installDir: editor.INC_PATH + "/viewport"
            qbs.installPrefix: editor.PREFIX
        }
    }
}
