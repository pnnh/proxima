#pragma once

#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, SciLexerLanguage) {
    SciLexerCPP,
    SciLexerPython,
    SciLexerJavaScript,
    SciLexerJava,
    SciLexerCSharp,
    SciLexerRust,
    SciLexerRuby,
    SciLexerPHP,
    SciLexerBash,
    SciLexerPowerShell,
    SciLexerFortran,
    SciLexerHTML,
    SciLexerXML,
    SciLexerCSS,
    SciLexerMarkdown,
    SciLexerLaTeX,
    SciLexerAsciiDoc,
    SciLexerSQL,
    SciLexerJSON,
    SciLexerYAML,
    SciLexerTOML,
    SciLexerMakefile,
    SciLexerR,
    SciLexerAsm,
    SciLexerPlainText,
};

@interface ScintillaObjCView : NSView

@property (nonatomic, assign) BOOL isReadOnly;
@property (nonatomic, assign) SciLexerLanguage lexerLanguage;
@property (nullable, nonatomic, copy) void (^onTextChange)(NSString *text);

- (instancetype)initWithFrame:(NSRect)frameRect;
- (void)setLexerLanguage:(SciLexerLanguage)language;
- (void)applySystemAppearanceTheme;
- (NSString *)getText;
- (void)setText:(NSString *)text;

@end

NS_ASSUME_NONNULL_END
