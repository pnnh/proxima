using System;
using Microsoft.UI.Xaml;
using CsTextEditor.Models;

namespace CsTextEditor.Editors;

public interface ICodeEditor
{
    FrameworkElement View { get; }

    string Text { get; set; }

    event EventHandler? TextChanged;

    void Select(int start, int length);

    int SelectionStart { get; }

    void Undo();
    void Redo();
    void Cut();
    void Copy();
    void Paste();
    void SelectAll();

    bool WordWrap { get; set; }

    double FontSize { get; set; }

    void SetLanguageMode(LanguageModeId mode);

    void FocusEditor();
}
