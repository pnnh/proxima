namespace CsTextEditor.Models;

/// <summary>
/// Single open document (in-memory). See specs/005-notepad-syntax-editor/data-model.md.
/// </summary>
public sealed class TextDocument
{
    public string? FilePath { get; set; }
    public string DisplayName { get; set; } = "Untitled";
    public string Content { get; set; } = string.Empty;
    public bool IsDirty { get; set; }
    public LanguageModeId LanguageMode { get; set; } = LanguageModeId.Plaintext;
    public string EncodingName { get; set; } = "utf-8";
    public bool HasBom { get; set; }

    public static TextDocument CreateUntitled()
    {
        return new TextDocument
        {
            FilePath = null,
            DisplayName = "Untitled",
            Content = string.Empty,
            IsDirty = false,
            LanguageMode = LanguageModeId.Plaintext,
            EncodingName = "utf-8",
            HasBom = false
        };
    }

    public void MarkClean()
    {
        IsDirty = false;
    }

    public void MarkDirty()
    {
        IsDirty = true;
    }

    public void ApplyLoaded(
        string? filePath,
        string displayName,
        string content,
        LanguageModeId languageMode,
        bool hasBom)
    {
        FilePath = filePath;
        DisplayName = displayName;
        Content = content;
        LanguageMode = languageMode;
        HasBom = hasBom;
        EncodingName = "utf-8";
        IsDirty = false;
    }
}
