import qbs

Project {
    id: buildtools
    property stringList srcFiles: [
        "*.cpp",
        "converter/*.cpp",
        "generated/*.cpp",
        "*.h",
        "converter/**/*.h",
    ]

    property stringList incPaths: [
        "../../../",
        "../../../engine/includes",
        "../../../engine/includes/resources",
        "../../../engine/includes/components",
        "../../../editor/includes",
        "../../../thirdparty/next/inc",
        "../../../thirdparty/next/inc/math",
        "../../../thirdparty/next/inc/core",
        "../../../thirdparty/zlib/src",
        "../../../thirdparty/minizip",
        "../../../thirdparty/ssl/include"
    ]

    DynamicLibrary {
        name: "buildtools"
        condition: buildtools.desktop
        files: buildtools.srcFiles
        Depends { name: "cpp" }
        Depends { name: "bundle" }
        Depends { name: "next-editor" }
        Depends { name: "engine-editor" }
        Depends { name: "editor" }
        Depends { name: "minizip" }
        bundle.isBundle: false

        cpp.defines: ["SHARED_DEFINE"]
        cpp.includePaths: buildtools.incPaths
        cpp.dynamicLibraries: [ "ssl", "crypto" ]
        cpp.cxxLanguageVersion: buildtools.languageVersion
        cpp.cxxStandardLibrary: buildtools.standardLibrary
        cpp.minimumMacosVersion: buildtools.osxVersion

        Properties {
            condition: qbs.targetOS.contains("windows")
            cpp.libraryPaths: [ "../../../thirdparty/ssl/lib" ]
            cpp.dynamicLibraries: outer.concat([
                "Ws2_32", "Crypt32", "Advapi32", "User32", "Gdi32"
            ])
        }

        Properties {
            condition: qbs.targetOS.contains("linux")
            cpp.rpaths: "$ORIGIN/../../lib"
        }

        Properties {
            condition: qbs.targetOS.contains("darwin")
            cpp.sonamePrefix: "@executable_path/plugins"
            cpp.libraryPaths: [ "/opt/homebrew/opt/openssl/lib" ]
        }

        Group {
            name: "Install Plugin"
            fileTagsFilter: ["dynamiclibrary", "dynamiclibrary_import"]
            qbs.install: true
            qbs.installDir: buildtools.PLUGINS_PATH
            qbs.installPrefix: buildtools.PREFIX
        }
    }
}
