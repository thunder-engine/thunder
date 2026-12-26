import qbs
import qbs.FileInfo
import qbs.Environment

Product {
    id: install
    name: "_install"
    condition: install.desktop

    Depends { name: "cpp" }

    property string suffix: {
        if(qbs.targetOS.contains("windows")) {
            return ".dll"
        } else if(qbs.targetOS.contains("darwin")) {
            return ".dylib"
        }
        return ".so"
    }

    Group {
        name: "Changed UUIDs list"
        files: [
            install.RESOURCE_ROOT + "/uuid.txt"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Shaders Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/shaders/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/shaders"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Shaders Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/shaders/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/editor/shaders"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Materials Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/materials/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/materials"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Fonts Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/fonts/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/fonts"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Materials Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/materials/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/editor/materials"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Meshes Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/meshes/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/meshes"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Meshes Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/meshes/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/editor/meshes"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Pipelines Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/pipelines/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/pipelines"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Templates Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/templates/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/templates"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Textures Engine"
        files: [
            install.RESOURCE_ROOT + "/engine/textures/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/engine/textures"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Textures Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/textures/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/editor/textures"
        qbs.installPrefix: install.PREFIX
    }
    Group {
        name: "Gizmos Editor"
        files: [
            install.RESOURCE_ROOT + "/editor/gizmos/*"
        ]
        qbs.install: true
        qbs.installDir: install.SDK_PATH + "/resources/editor/gizmos"
        qbs.installPrefix: install.PREFIX
    }
}
