import Foundation
import MTGravity
import ScintillaKit

struct FileTypeDetectionService {

    /// Returns the ScintillaLexer best suited for the given file URL.
    /// Uses file extension first; falls back to libmagic MIME detection.
    static func lexer(for url: URL) -> ScintillaLexer {
        let filename = url.lastPathComponent.lowercased()
        let ext = url.pathExtension.lowercased()

        if let lexer = lexerByFilename(filename) ?? lexerByExtension(ext) {
            return lexer
        }

        return lexerByMime(for: url) ?? .plaintext
    }

    static func detectLexer(for url: URL) -> ScintillaLexer {
        lexer(for: url)
    }

    // MARK: - Extension mapping

    private static func lexerByFilename(_ filename: String) -> ScintillaLexer? {
        switch filename {
        case "makefile", "gnumakefile":
            return .makefile
        case ".env", ".gitignore", ".editorconfig":
            return .plaintext
        default:
            return nil
        }
    }

    private static func lexerByExtension(_ ext: String) -> ScintillaLexer? {
        switch ext {
        case "c", "cc", "cpp", "cxx", "c++", "h", "hh", "hpp", "hxx":
            return .cpp
        case "m", "mm":
            return .cpp
        case "swift":
            return .swift
        case "py", "pyw":
            return .python
        case "js", "mjs", "cjs", "ts", "tsx", "jsx":
            return .javascript
        case "java":
            return .java
        case "cs":
            return .csharp
        case "rs":
            return .rust
        case "rb", "rake", "gemspec":
            return .ruby
        case "php", "php3", "php4", "php5", "phtml":
            return .php
        case "sh", "bash", "zsh", "ksh", "fish":
            return .bash
        case "ps1", "psm1", "psd1":
            return .powershell
        case "f", "f90", "f95", "f03", "for":
            return .fortran
        case "html", "htm", "xhtml", "shtml":
            return .html
        case "xml", "plist", "xsd", "xsl", "xslt", "svg", "rss", "atom":
            return .xml
        case "css", "scss", "less", "sass":
            return .css
        case "md", "markdown", "mdown":
            return .markdown
        case "tex", "latex", "sty", "cls":
            return .latex
        case "adoc", "asciidoc", "asc":
            return .asciidoc
        case "sql":
            return .sql
        case "json", "jsonl", "ndjson":
            return .json
        case "yaml", "yml":
            return .yaml
        case "toml":
            return .toml
        case "mk", "mak":
            return .makefile
        case "r", "rmd":
            return .r
        case "asm", "s":
            return .asm
        case "go":
            return .go
        case "lua":
            return .lua
        case "rst":
            return .rst
        case "txt", "text", "log", "csv", "tsv", "env", "lock",
             "ini", "cfg", "conf", "properties":
            return .plaintext
        default:
            return nil
        }
    }

    // MARK: - MIME fallback via libmagic

    private static func lexerByMime(for url: URL) -> ScintillaLexer? {
        let mime = detectedMimeType(for: url)
        guard !mime.isEmpty else { return nil }

        switch mime {
        case "text/x-c", "text/x-c++", "text/x-objective-c", "text/x-objective-c++":
            return .cpp
        case "text/x-swift":
            return .swift
        case "text/x-python", "text/x-script.python":
            return .python
        case "text/javascript", "application/javascript", "text/typescript", "application/x-typescript":
            return .javascript
        case "text/x-java", "text/x-java-source":
            return .java
        case "text/x-csharp":
            return .csharp
        case "text/x-rust", "text/rust":
            return .rust
        case "text/x-ruby":
            return .ruby
        case "application/x-httpd-php", "text/x-php":
            return .php
        case "text/x-shellscript", "application/x-sh", "application/x-shellscript":
            return .bash
        case "text/x-powershell":
            return .powershell
        case "text/x-fortran":
            return .fortran
        case "text/html":
            return .html
        case "text/xml", "application/xml", "image/svg+xml", "application/x-plist":
            return .xml
        case "text/css":
            return .css
        case "text/markdown", "text/x-markdown":
            return .markdown
        case "application/json":
            return .json
        case "application/x-yaml", "text/yaml", "text/x-yaml":
            return .yaml
        case "application/toml", "text/x-toml":
            return .toml
        case "text/x-makefile":
            return .makefile
        case "text/x-rsrc", "text/x-r":
            return .r
        case "text/x-asm":
            return .asm
        case "text/x-go":
            return .go
        case "text/x-lua":
            return .lua
        case "text/x-rst", "text/prs.fallenstein.rst":
            return .rst
        case let mime where mime.hasPrefix("text/"):
            return .plaintext
        default:
            return nil
        }
    }

    private static func detectedMimeType(for url: URL) -> String {
        let mimeString = kepler.KPFileMagic.DetectMimeType(std.string(url.path))
        return String(mimeString)
    }
}
