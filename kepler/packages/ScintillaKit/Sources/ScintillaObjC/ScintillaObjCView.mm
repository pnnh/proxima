#import "include/ScintillaObjCView.h"

#import "ScintillaView.h"
#import "ScintillaC.h"

#include "ILexer.h"
#include "Lexilla.h"
#include "Scintilla.h"

@interface ScintillaObjCView ()

@property (nonatomic, strong) ScintillaView *editorView;

- (void)commonInit;

@end

@implementation ScintillaObjCView

- (instancetype)initWithFrame:(NSRect)frameRect {
    self = [super initWithFrame:frameRect];
    if (self) {
        [self commonInit];
    }
    return self;
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [super initWithCoder:coder];
    if (self) {
        [self commonInit];
    }
    return self;
}

- (void)commonInit {
    ScintillaC_initialize();

    _editorView = [[ScintillaView alloc] initWithFrame:self.bounds];
    _editorView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [self addSubview:_editorView];

    _isReadOnly = NO;
    _lexerLanguage = SciLexerPlainText;

    [_editorView setEditable:YES];
    NSFont *font = [NSFont monospacedSystemFontOfSize:13.0 weight:NSFontWeightRegular];
    [_editorView setFontName:font.fontName
                        size:13
                        bold:NO
                      italic:NO];
    [_editorView setGeneralProperty:SCI_SETCODEPAGE value:SC_CP_UTF8];
    [_editorView setGeneralProperty:SCI_SETMARGINTYPEN parameter:0 value:SC_MARGIN_NUMBER];
    [_editorView setGeneralProperty:SCI_SETMARGINWIDTHN parameter:0 value:44];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(textDidChange:)
                                                 name:NSTextDidChangeNotification
                                               object:_editorView];

    [self setLexerLanguage:SciLexerPlainText];
    [self applySystemAppearanceTheme];
}

- (void)textDidChange:(NSNotification *)notification {
    if (notification.object != self.editorView) {
        return;
    }

    if (self.onTextChange) {
        self.onTextChange([self getText]);
    }
}

- (void)setIsReadOnly:(BOOL)isReadOnly {
    _isReadOnly = isReadOnly;
    [self.editorView setEditable:!isReadOnly];
}

- (void)setLexerLanguage:(SciLexerLanguage)language {
    _lexerLanguage = language;

    const char *lexerName = NULL;
    switch (language) {
        case SciLexerCPP:
        case SciLexerJavaScript:
        case SciLexerJava:
        case SciLexerCSharp:
            lexerName = "cpp";
            break;
        case SciLexerPython:
            lexerName = "python";
            break;
        case SciLexerRust:
            lexerName = "rust";
            break;
        case SciLexerRuby:
            lexerName = "ruby";
            break;
        case SciLexerPHP:
            lexerName = "phpscript";
            break;
        case SciLexerBash:
            lexerName = "bash";
            break;
        case SciLexerPowerShell:
            lexerName = "powershell";
            break;
        case SciLexerFortran:
            lexerName = "fortran";
            break;
        case SciLexerHTML:
            lexerName = "hypertext";
            break;
        case SciLexerXML:
            lexerName = "xml";
            break;
        case SciLexerCSS:
            lexerName = "css";
            break;
        case SciLexerMarkdown:
            lexerName = "markdown";
            break;
        case SciLexerLaTeX:
            lexerName = "tex";
            break;
        case SciLexerAsciiDoc:
            lexerName = "asciidoc";
            break;
        case SciLexerSQL:
            lexerName = "sql";
            break;
        case SciLexerJSON:
            lexerName = "json";
            break;
        case SciLexerYAML:
            lexerName = "yaml";
            break;
        case SciLexerTOML:
            lexerName = "props";
            break;
        case SciLexerMakefile:
            lexerName = "makefile";
            break;
        case SciLexerR:
            lexerName = "r";
            break;
        case SciLexerAsm:
            lexerName = "asm";
            break;
        case SciLexerPlainText:
            lexerName = NULL;
            break;
    }

    ILexer5 *lexer = lexerName ? CreateLexer(lexerName) : nullptr;
    [self.editorView setReferenceProperty:SCI_SETILEXER parameter:0 value:lexer];
    [self.editorView setGeneralProperty:SCI_COLOURISE parameter:0 value:-1];
}

- (void)applySystemAppearanceTheme {
    NSAppearanceName match = [self.effectiveAppearance bestMatchFromAppearancesWithNames:@[
        NSAppearanceNameAqua,
        NSAppearanceNameDarkAqua,
    ]];
    BOOL isDark = [match isEqualToString:NSAppearanceNameDarkAqua];

    NSColor *backgroundColor = isDark
        ? [NSColor colorWithRed:0.11 green:0.12 blue:0.14 alpha:1.0]
        : [NSColor colorWithRed:1.0 green:1.0 blue:1.0 alpha:1.0];
    NSColor *textColor = isDark
        ? [NSColor colorWithRed:0.86 green:0.89 blue:0.93 alpha:1.0]
        : [NSColor colorWithRed:0.11 green:0.12 blue:0.14 alpha:1.0];
    NSColor *selectionColor = isDark
        ? [NSColor colorWithRed:0.23 green:0.36 blue:0.56 alpha:1.0]
        : [NSColor colorWithRed:0.73 green:0.84 blue:0.97 alpha:1.0];
    NSColor *lineNumberBackground = isDark
        ? [NSColor colorWithRed:0.14 green:0.16 blue:0.18 alpha:1.0]
        : [NSColor colorWithRed:0.95 green:0.95 blue:0.96 alpha:1.0];
    NSColor *lineNumberText = isDark
        ? [NSColor colorWithRed:0.46 green:0.51 blue:0.58 alpha:1.0]
        : [NSColor colorWithRed:0.48 green:0.50 blue:0.54 alpha:1.0];
    NSColor *caretLineColor = isDark
        ? [NSColor colorWithRed:0.17 green:0.19 blue:0.22 alpha:1.0]
        : [NSColor colorWithRed:0.96 green:0.97 blue:0.99 alpha:1.0];

    NSFont *font = [NSFont monospacedSystemFontOfSize:13.0 weight:NSFontWeightRegular];
    [self.editorView setStringProperty:SCI_STYLESETFONT parameter:STYLE_DEFAULT value:font.fontName];
    [self.editorView setGeneralProperty:SCI_STYLESETSIZE parameter:STYLE_DEFAULT value:13];
    [self.editorView setColorProperty:SCI_STYLESETFORE parameter:STYLE_DEFAULT value:textColor];
    [self.editorView setColorProperty:SCI_STYLESETBACK parameter:STYLE_DEFAULT value:backgroundColor];
    [self.editorView setGeneralProperty:SCI_STYLECLEARALL parameter:0 value:0];

    [self.editorView setColorProperty:SCI_STYLESETFORE parameter:STYLE_LINENUMBER value:lineNumberText];
    [self.editorView setColorProperty:SCI_STYLESETBACK parameter:STYLE_LINENUMBER value:lineNumberBackground];
    [self.editorView setColorProperty:SCI_SETMARGINBACKN parameter:0 value:lineNumberBackground];
    [self.editorView setColorProperty:SCI_SETSELFORE parameter:1 value:textColor];
    [self.editorView setColorProperty:SCI_SETSELBACK parameter:1 value:selectionColor];
    [self.editorView setColorProperty:SCI_SETCARETFORE parameter:0 value:textColor];
    [self.editorView setGeneralProperty:SCI_SETCARETLINEVISIBLE parameter:0 value:1];
    [self.editorView setColorProperty:SCI_SETCARETLINEBACK parameter:0 value:caretLineColor];
    [self.editorView setGeneralProperty:SCI_SETCARETLINEBACKALPHA parameter:0 value:120];
}

- (void)viewDidChangeEffectiveAppearance {
    [super viewDidChangeEffectiveAppearance];
    [self applySystemAppearanceTheme];
}

- (NSString *)getText {
    return self.editorView.string ?: @"";
}

- (void)setText:(NSString *)text {
    [self.editorView setString:text ?: @""];
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

@end
