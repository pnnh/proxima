#import "include/ScintillaObjCView.h"

#import "ScintillaView.h"
#import "ScintillaC.h"

#include "ILexer.h"
#include "Lexilla.h"
#include "Scintilla.h"
#include "SciLexer.h"

@interface ScintillaObjCView ()

@property (nonatomic, strong) ScintillaView *editorView;

- (void)commonInit;
- (void)applySyntaxColorsForLexer:(SciLexerLanguage)language isDark:(BOOL)dark;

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
    // SCI_COLOURISE is called by applySystemAppearanceTheme after style colors are set.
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

    // Apply per-lexer syntax highlight colors on top of the cleared styles.
    [self applySyntaxColorsForLexer:_lexerLanguage isDark:isDark];

    // Re-colourise so the newly set style colors take effect on existing text.
    [self.editorView setGeneralProperty:SCI_COLOURISE parameter:0 value:-1];
}

- (void)viewDidChangeEffectiveAppearance {
    [super viewDidChangeEffectiveAppearance];
    [self applySystemAppearanceTheme];
}

- (void)applySyntaxColorsForLexer:(SciLexerLanguage)language isDark:(BOOL)dark {
    void (^fg)(int, NSColor *) = ^(int style, NSColor *color) {
        [self.editorView setColorProperty:SCI_STYLESETFORE parameter:style value:color];
    };

    // GitHub-inspired syntax color palette
    NSColor *comment   = dark ? [NSColor colorWithRed:0.545 green:0.580 blue:0.620 alpha:1.0]
                               : [NSColor colorWithRed:0.416 green:0.451 blue:0.490 alpha:1.0];
    NSColor *string    = dark ? [NSColor colorWithRed:0.647 green:0.839 blue:1.000 alpha:1.0]
                               : [NSColor colorWithRed:0.012 green:0.184 blue:0.384 alpha:1.0];
    NSColor *keyword   = dark ? [NSColor colorWithRed:1.000 green:0.482 blue:0.447 alpha:1.0]
                               : [NSColor colorWithRed:0.843 green:0.227 blue:0.286 alpha:1.0];
    NSColor *number    = dark ? [NSColor colorWithRed:0.475 green:0.753 blue:1.000 alpha:1.0]
                               : [NSColor colorWithRed:0.000 green:0.361 blue:0.773 alpha:1.0];
    NSColor *typeClass = dark ? [NSColor colorWithRed:0.824 green:0.659 blue:1.000 alpha:1.0]
                               : [NSColor colorWithRed:0.435 green:0.259 blue:0.757 alpha:1.0];
    NSColor *preproc   = dark ? [NSColor colorWithRed:1.000 green:0.651 blue:0.341 alpha:1.0]
                               : [NSColor colorWithRed:0.890 green:0.384 blue:0.035 alpha:1.0];
    NSColor *attribute = dark ? [NSColor colorWithRed:0.494 green:0.906 blue:0.529 alpha:1.0]
                               : [NSColor colorWithRed:0.133 green:0.525 blue:0.227 alpha:1.0];

    switch (language) {
        case SciLexerCPP:
        case SciLexerJavaScript:
        case SciLexerJava:
        case SciLexerCSharp:
        case SciLexerRust:
            fg(SCE_C_COMMENT,        comment);
            fg(SCE_C_COMMENTLINE,    comment);
            fg(SCE_C_COMMENTDOC,     comment);
            fg(SCE_C_NUMBER,         number);
            fg(SCE_C_WORD,           keyword);
            fg(SCE_C_STRING,         string);
            fg(SCE_C_CHARACTER,      string);
            fg(SCE_C_PREPROCESSOR,   preproc);
            fg(SCE_C_COMMENTLINEDOC, comment);
            fg(SCE_C_WORD2,          keyword);
            fg(SCE_C_GLOBALCLASS,    typeClass);
            break;
        case SciLexerPHP:
            fg(SCE_HPHP_COMMENT,     comment);
            fg(SCE_HPHP_COMMENTLINE, comment);
            fg(SCE_HPHP_NUMBER,      number);
            fg(SCE_HPHP_WORD,        keyword);
            fg(SCE_HPHP_HSTRING,     string);
            fg(SCE_HPHP_SIMPLESTRING,string);
            fg(SCE_HPHP_VARIABLE,    preproc);
            fg(SCE_HPHP_OPERATOR,    attribute);
            break;
        case SciLexerPython:
            fg(SCE_P_COMMENTLINE,    comment);
            fg(SCE_P_NUMBER,         number);
            fg(SCE_P_STRING,         string);
            fg(SCE_P_CHARACTER,      string);
            fg(SCE_P_WORD,           keyword);
            fg(SCE_P_TRIPLE,         string);
            fg(SCE_P_TRIPLEDOUBLE,   string);
            fg(SCE_P_CLASSNAME,      typeClass);
            fg(SCE_P_DEFNAME,        attribute);
            fg(SCE_P_COMMENTBLOCK,   comment);
            fg(SCE_P_WORD2,          keyword);
            fg(SCE_P_DECORATOR,      preproc);
            break;
        case SciLexerRuby:
            fg(SCE_RB_COMMENTLINE,   comment);
            fg(SCE_RB_NUMBER,        number);
            fg(SCE_RB_STRING,        string);
            fg(SCE_RB_CHARACTER,     string);
            fg(SCE_RB_WORD,          keyword);
            fg(SCE_RB_CLASSNAME,     typeClass);
            fg(SCE_RB_DEFNAME,       attribute);
            fg(SCE_RB_GLOBAL,        preproc);
            fg(SCE_RB_SYMBOL,        attribute);
            fg(SCE_RB_MODULE_NAME,   typeClass);
            break;
        case SciLexerBash:
            fg(SCE_SH_COMMENTLINE,   comment);
            fg(SCE_SH_NUMBER,        number);
            fg(SCE_SH_WORD,          keyword);
            fg(SCE_SH_STRING,        string);
            fg(SCE_SH_CHARACTER,     string);
            fg(SCE_SH_SCALAR,        preproc);
            fg(SCE_SH_PARAM,         preproc);
            fg(SCE_SH_BACKTICKS,     string);
            break;
        case SciLexerPowerShell:
            fg(SCE_POWERSHELL_COMMENT,       comment);
            fg(SCE_POWERSHELL_STRING,        string);
            fg(SCE_POWERSHELL_CHARACTER,     string);
            fg(SCE_POWERSHELL_NUMBER,        number);
            fg(SCE_POWERSHELL_VARIABLE,      preproc);
            fg(SCE_POWERSHELL_KEYWORD,       keyword);
            fg(SCE_POWERSHELL_CMDLET,        attribute);
            fg(SCE_POWERSHELL_COMMENTSTREAM, comment);
            break;
        case SciLexerHTML:
        case SciLexerXML:
            fg(SCE_H_TAG,          keyword);
            fg(SCE_H_ATTRIBUTE,    attribute);
            fg(SCE_H_DOUBLESTRING, string);
            fg(SCE_H_SINGLESTRING, string);
            fg(SCE_H_COMMENT,      comment);
            fg(SCE_H_ENTITY,       preproc);
            fg(SCE_H_XMLSTART,     keyword);
            fg(SCE_H_XMLEND,       keyword);
            fg(SCE_H_CDATA,        string);
            break;
        case SciLexerCSS:
            fg(SCE_CSS_TAG,            keyword);
            fg(SCE_CSS_CLASS,          typeClass);
            fg(SCE_CSS_PSEUDOCLASS,    attribute);
            fg(SCE_CSS_COMMENT,        comment);
            fg(SCE_CSS_ID,             typeClass);
            fg(SCE_CSS_IDENTIFIER,     attribute);
            fg(SCE_CSS_VALUE,          string);
            fg(SCE_CSS_IMPORTANT,      keyword);
            fg(SCE_CSS_DIRECTIVE,      preproc);
            fg(SCE_CSS_DOUBLESTRING,   string);
            fg(SCE_CSS_SINGLESTRING,   string);
            fg(SCE_CSS_VARIABLE,       preproc);
            break;
        case SciLexerMarkdown:
            fg(SCE_MARKDOWN_STRONG1,    keyword);
            fg(SCE_MARKDOWN_STRONG2,    keyword);
            fg(SCE_MARKDOWN_EM1,        typeClass);
            fg(SCE_MARKDOWN_EM2,        typeClass);
            fg(SCE_MARKDOWN_HEADER1,    preproc);
            fg(SCE_MARKDOWN_HEADER2,    preproc);
            fg(SCE_MARKDOWN_HEADER3,    preproc);
            fg(SCE_MARKDOWN_HEADER4,    preproc);
            fg(SCE_MARKDOWN_HEADER5,    preproc);
            fg(SCE_MARKDOWN_HEADER6,    preproc);
            fg(SCE_MARKDOWN_BLOCKQUOTE, comment);
            fg(SCE_MARKDOWN_CODE,       string);
            fg(SCE_MARKDOWN_CODE2,      string);
            fg(SCE_MARKDOWN_CODEBK,     string);
            fg(SCE_MARKDOWN_LINK,       attribute);
            fg(SCE_MARKDOWN_HRULE,      comment);
            break;
        case SciLexerSQL:
            fg(SCE_SQL_COMMENT,        comment);
            fg(SCE_SQL_COMMENTLINE,    comment);
            fg(SCE_SQL_COMMENTDOC,     comment);
            fg(SCE_SQL_NUMBER,         number);
            fg(SCE_SQL_WORD,           keyword);
            fg(SCE_SQL_STRING,         string);
            fg(SCE_SQL_CHARACTER,      string);
            fg(SCE_SQL_WORD2,          typeClass);
            fg(SCE_SQL_COMMENTLINEDOC, comment);
            break;
        case SciLexerJSON:
            fg(SCE_JSON_NUMBER,       number);
            fg(SCE_JSON_STRING,       string);
            fg(SCE_JSON_PROPERTYNAME, attribute);
            fg(SCE_JSON_LINECOMMENT,  comment);
            fg(SCE_JSON_BLOCKCOMMENT, comment);
            fg(SCE_JSON_KEYWORD,      keyword);
            break;
        case SciLexerYAML:
            fg(SCE_YAML_COMMENT,    comment);
            fg(SCE_YAML_IDENTIFIER, attribute);
            fg(SCE_YAML_KEYWORD,    keyword);
            fg(SCE_YAML_NUMBER,     number);
            fg(SCE_YAML_TEXT,       string);
            fg(SCE_YAML_DOCUMENT,   preproc);
            fg(SCE_YAML_REFERENCE,  preproc);
            break;
        case SciLexerTOML:
            fg(SCE_PROPS_COMMENT,    comment);
            fg(SCE_PROPS_SECTION,    keyword);
            fg(SCE_PROPS_ASSIGNMENT, number);
            fg(SCE_PROPS_KEY,        attribute);
            break;
        case SciLexerLaTeX:
            fg(SCE_TEX_SPECIAL, keyword);
            fg(SCE_TEX_GROUP,   typeClass);
            fg(SCE_TEX_SYMBOL,  number);
            fg(SCE_TEX_COMMAND, attribute);
            break;
        case SciLexerAsciiDoc:
            fg(SCE_ASCIIDOC_STRONG1,    keyword);
            fg(SCE_ASCIIDOC_STRONG2,    keyword);
            fg(SCE_ASCIIDOC_EM1,        typeClass);
            fg(SCE_ASCIIDOC_EM2,        typeClass);
            fg(SCE_ASCIIDOC_HEADER1,    preproc);
            fg(SCE_ASCIIDOC_HEADER2,    preproc);
            fg(SCE_ASCIIDOC_HEADER3,    preproc);
            fg(SCE_ASCIIDOC_HEADER4,    preproc);
            fg(SCE_ASCIIDOC_HEADER5,    preproc);
            fg(SCE_ASCIIDOC_HEADER6,    preproc);
            fg(SCE_ASCIIDOC_BLOCKQUOTE, comment);
            fg(SCE_ASCIIDOC_CODEBK,     string);
            fg(SCE_ASCIIDOC_LITERAL,    string);
            fg(SCE_ASCIIDOC_LINK,       attribute);
            fg(SCE_ASCIIDOC_COMMENT,    comment);
            fg(SCE_ASCIIDOC_COMMENTBK,  comment);
            break;
        case SciLexerFortran:
            fg(SCE_F_COMMENT,      comment);
            fg(SCE_F_NUMBER,       number);
            fg(SCE_F_STRING1,      string);
            fg(SCE_F_STRING2,      string);
            fg(SCE_F_WORD,         keyword);
            fg(SCE_F_WORD2,        typeClass);
            fg(SCE_F_WORD3,        attribute);
            fg(SCE_F_PREPROCESSOR, preproc);
            break;
        case SciLexerMakefile:
            fg(SCE_MAKE_COMMENT,      comment);
            fg(SCE_MAKE_PREPROCESSOR, preproc);
            fg(SCE_MAKE_IDENTIFIER,   attribute);
            fg(SCE_MAKE_TARGET,       keyword);
            break;
        case SciLexerR:
            fg(SCE_R_COMMENT,    comment);
            fg(SCE_R_NUMBER,     number);
            fg(SCE_R_STRING,     string);
            fg(SCE_R_STRING2,    string);
            fg(SCE_R_KWORD,      keyword);
            fg(SCE_R_BASEKWORD,  keyword);
            fg(SCE_R_OTHERKWORD, typeClass);
            break;
        case SciLexerAsm:
            fg(SCE_ASM_COMMENT,           comment);
            fg(SCE_ASM_NUMBER,            number);
            fg(SCE_ASM_STRING,            string);
            fg(SCE_ASM_CPUINSTRUCTION,    keyword);
            fg(SCE_ASM_MATHINSTRUCTION,   keyword);
            fg(SCE_ASM_REGISTER,          typeClass);
            fg(SCE_ASM_DIRECTIVE,         preproc);
            fg(SCE_ASM_DIRECTIVEOPERAND,  attribute);
            break;
        case SciLexerPlainText:
        default:
            break;
    }
}

- (NSString *)getText {
    return self.editorView.string ?: @"";
}

- (void)setText:(NSString *)text {
    // SCI_SETTEXT is blocked when the document is read-only, so temporarily
    // allow editing for programmatic text setting.
    if (_isReadOnly) {
        [self.editorView setEditable:YES];
    }
    [self.editorView setString:text ?: @""];
    if (_isReadOnly) {
        [self.editorView setEditable:NO];
    }
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

@end
