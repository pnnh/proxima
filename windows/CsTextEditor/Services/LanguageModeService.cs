using System;
using System.Collections.Generic;
using System.IO;
using CsTextEditor.Models;

namespace CsTextEditor.Services;

public sealed class LanguageModeService
{
    private static readonly Dictionary<string, LanguageModeId> ExtensionMap = new(StringComparer.OrdinalIgnoreCase)
    {
        [".txt"] = LanguageModeId.Plaintext,
        [".cs"] = LanguageModeId.Csharp,
        [".csx"] = LanguageModeId.Csharp,
        [".c"] = LanguageModeId.Cpp,
        [".h"] = LanguageModeId.Cpp,
        [".cpp"] = LanguageModeId.Cpp,
        [".hpp"] = LanguageModeId.Cpp,
        [".cc"] = LanguageModeId.Cpp,
        [".hxx"] = LanguageModeId.Cpp,
        [".py"] = LanguageModeId.Python,
        [".pyw"] = LanguageModeId.Python,
        [".js"] = LanguageModeId.Javascript,
        [".mjs"] = LanguageModeId.Javascript,
        [".cjs"] = LanguageModeId.Javascript,
        [".ts"] = LanguageModeId.Typescript,
        [".tsx"] = LanguageModeId.Typescript,
        [".json"] = LanguageModeId.Json,
        [".jsonc"] = LanguageModeId.Json,
        [".xml"] = LanguageModeId.Xml,
        [".xaml"] = LanguageModeId.Xml,
        [".csproj"] = LanguageModeId.Xml,
        [".props"] = LanguageModeId.Xml,
        [".targets"] = LanguageModeId.Xml,
        [".html"] = LanguageModeId.Html,
        [".htm"] = LanguageModeId.Html,
        [".md"] = LanguageModeId.Markdown,
        [".markdown"] = LanguageModeId.Markdown
    };

    public LanguageModeId FromPath(string? pathOrName)
    {
        if (string.IsNullOrWhiteSpace(pathOrName))
        {
            return LanguageModeId.Plaintext;
        }

        var ext = Path.GetExtension(pathOrName);
        if (string.IsNullOrEmpty(ext))
        {
            return LanguageModeId.Plaintext;
        }

        return ExtensionMap.TryGetValue(ext, out var mode) ? mode : LanguageModeId.Plaintext;
    }

    public static string ToWinUiEditHighlightKey(LanguageModeId mode) => mode switch
    {
        LanguageModeId.Csharp => "csharp",
        LanguageModeId.Cpp => "cpp",
        LanguageModeId.Python => "python",
        LanguageModeId.Javascript => "javascript",
        LanguageModeId.Typescript => "typescript",
        LanguageModeId.Json => "json",
        LanguageModeId.Xml => "xml",
        LanguageModeId.Html => "html",
        LanguageModeId.Markdown => "markdown",
        _ => "plaintext"
    };
}
