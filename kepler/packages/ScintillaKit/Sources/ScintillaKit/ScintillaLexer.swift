import Foundation

public enum ScintillaLexer: CaseIterable, Identifiable {
    case cpp
    case python
    case javascript
    case java
    case csharp
    case rust
    case ruby
    case php
    case bash
    case powershell
    case fortran
    case html
    case xml
    case css
    case markdown
    case latex
    case asciidoc
    case sql
    case json
    case yaml
    case toml
    case makefile
    case r
    case asm
    case plaintext
    case swift
    case go
    case lua
    case rst

    public var id: String {
        String(describing: self)
    }

    public var displayName: String {
        switch self {
        case .cpp:
            return "C/C++"
        case .python:
            return "Python"
        case .javascript:
            return "JavaScript"
        case .java:
            return "Java"
        case .csharp:
            return "C#"
        case .rust:
            return "Rust"
        case .ruby:
            return "Ruby"
        case .php:
            return "PHP"
        case .bash:
            return "Bash"
        case .powershell:
            return "PowerShell"
        case .fortran:
            return "Fortran"
        case .html:
            return "HTML"
        case .xml:
            return "XML"
        case .css:
            return "CSS"
        case .markdown:
            return "Markdown"
        case .latex:
            return "LaTeX"
        case .asciidoc:
            return "AsciiDoc"
        case .sql:
            return "SQL"
        case .json:
            return "JSON"
        case .yaml:
            return "YAML"
        case .toml:
            return "TOML"
        case .makefile:
            return "Makefile"
        case .r:
            return "R"
        case .asm:
            return "Assembly"
        case .plaintext:
            return "Plain Text"
        case .swift:
            return "Swift"
        case .go:
            return "Go"
        case .lua:
            return "Lua"
        case .rst:
            return "reStructuredText"
        }
    }
}
