import AppKit
import ScintillaObjC
import SwiftUI

public struct ScintillaEditorView: NSViewRepresentable {
    public typealias NSViewType = ScintillaObjCView

    @Binding public var text: String
    public var isReadOnly: Bool
    public var lexer: ScintillaLexer
    public var onTextChange: ((String) -> Void)?

    public init(
        text: Binding<String>,
        isReadOnly: Bool = false,
        lexer: ScintillaLexer = .plaintext,
        onTextChange: ((String) -> Void)? = nil
    ) {
        self._text = text
        self.isReadOnly = isReadOnly
        self.lexer = lexer
        self.onTextChange = onTextChange
    }

    public func makeCoordinator() -> Coordinator {
        Coordinator(self)
    }

    public func makeNSView(context: Context) -> ScintillaObjCView {
        let view = ScintillaObjCView(frame: .zero)
        view.isReadOnly = isReadOnly
        view.lexerLanguage = mapLexer(lexer)
        view.setText(text)
        view.applySystemAppearanceTheme()
        view.onTextChange = { newText in
            context.coordinator.handleTextChange(newText)
        }
        return view
    }

    public func updateNSView(_ nsView: ScintillaObjCView, context: Context) {
        context.coordinator.parent = self

        if nsView.getText() != text {
            nsView.setText(text)
        }

        nsView.isReadOnly = isReadOnly
        nsView.lexerLanguage = mapLexer(lexer)
        nsView.applySystemAppearanceTheme()
    }

    private func mapLexer(_ lexer: ScintillaLexer) -> SciLexerLanguage {
        let rawValue: Int

        switch lexer {
        case .cpp, .java, .javascript, .csharp, .go:
            rawValue = 0
        case .python:
            rawValue = 1
        case .rust:
            rawValue = 5
        case .ruby:
            rawValue = 6
        case .php:
            rawValue = 7
        case .bash:
            rawValue = 8
        case .powershell:
            rawValue = 9
        case .fortran:
            rawValue = 10
        case .html:
            rawValue = 11
        case .xml:
            rawValue = 12
        case .css:
            rawValue = 13
        case .markdown:
            rawValue = 14
        case .latex:
            rawValue = 15
        case .asciidoc:
            rawValue = 16
        case .sql:
            rawValue = 17
        case .json:
            rawValue = 18
        case .yaml:
            rawValue = 19
        case .toml:
            rawValue = 20
        case .makefile:
            rawValue = 21
        case .r:
            rawValue = 22
        case .asm:
            rawValue = 23
        case .plaintext, .swift, .lua, .rst:
            rawValue = 24
        }

        return SciLexerLanguage(rawValue: rawValue)!
    }

    public final class Coordinator: NSObject {
        var parent: ScintillaEditorView

        init(_ parent: ScintillaEditorView) {
            self.parent = parent
        }

        func handleTextChange(_ text: String) {
            DispatchQueue.main.async {
                self.parent.text = text
                self.parent.onTextChange?(text)
            }
        }
    }
}
