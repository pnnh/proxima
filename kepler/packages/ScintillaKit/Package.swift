// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "ScintillaKit",
    platforms: [.macOS(.v13)],
    products: [
        .library(name: "ScintillaKit", targets: ["ScintillaKit"]),
    ],
    targets: [
        .target(
            name: "ScintillaC",
            path: "Sources/ScintillaC",
            publicHeadersPath: "include",
            cxxSettings: [
                .define("SCI_LEXER"),
                .define("NDEBUG"),
                .headerSearchPath("include"),
                .headerSearchPath("scintilla/include"),
                .headerSearchPath("scintilla/src"),
                .headerSearchPath("lexilla/include"),
                .headerSearchPath("lexilla/lexlib"),
                .headerSearchPath("lexilla/src"),
            ]
        ),
        .target(
            name: "ScintillaObjC",
            dependencies: ["ScintillaC"],
            path: "Sources/ScintillaObjC",
            publicHeadersPath: "include",
            cxxSettings: [
                .define("SCI_LEXER"),
                .headerSearchPath("include"),
                .headerSearchPath("scintilla-cocoa"),
                .headerSearchPath("../ScintillaC/include"),
                .headerSearchPath("../ScintillaC/scintilla/include"),
                .headerSearchPath("../ScintillaC/scintilla/src"),
                .headerSearchPath("../ScintillaC/lexilla/include"),
                .headerSearchPath("../ScintillaC/lexilla/lexlib"),
            ],
            linkerSettings: [
                .linkedFramework("AppKit"),
                .linkedFramework("QuartzCore"),
            ]
        ),
        .target(
            name: "ScintillaKit",
            dependencies: ["ScintillaObjC"],
            path: "Sources/ScintillaKit"
        ),
    ],
    swiftLanguageVersions: [.v5],
    cxxLanguageStandard: .cxx17
)
