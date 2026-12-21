import qbs

Project {
    id: pcg

    references: [
        "shadergraph"
    ]

    DynamicLibrary {
        name: "pcg"
        condition: pcg.desktop
        files: []
    }
}