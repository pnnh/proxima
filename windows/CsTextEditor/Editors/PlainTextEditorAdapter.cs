using System;
using System.Threading.Tasks;
using CsTextEditor.Models;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Windows.ApplicationModel.DataTransfer;

namespace CsTextEditor.Editors;

/// <summary>
/// Phase A / fallback editor host using a multiline WinUI TextBox.
/// </summary>
public sealed class PlainTextEditorAdapter : ICodeEditor
{
    private readonly TextBox _textBox;
    private double _fontSize = 14;
    private bool _suppressTextChanged;

    public PlainTextEditorAdapter()
    {
        _textBox = new TextBox
        {
            AcceptsReturn = true,
            TextWrapping = TextWrapping.NoWrap,
            FontFamily = new Microsoft.UI.Xaml.Media.FontFamily("Consolas"),
            FontSize = _fontSize,
            BorderThickness = new Thickness(0),
            Padding = new Thickness(8),
            HorizontalAlignment = HorizontalAlignment.Stretch,
            VerticalAlignment = VerticalAlignment.Stretch
        };

        ScrollViewer.SetHorizontalScrollBarVisibility(_textBox, ScrollBarVisibility.Auto);
        ScrollViewer.SetVerticalScrollBarVisibility(_textBox, ScrollBarVisibility.Auto);

        View = _textBox;

        _textBox.TextChanged += (_, _) =>
        {
            if (!_suppressTextChanged)
            {
                TextChanged?.Invoke(this, EventArgs.Empty);
            }
        };
    }

    public FrameworkElement View { get; }

    public string Text
    {
        get => _textBox.Text ?? string.Empty;
        set
        {
            _suppressTextChanged = true;
            try
            {
                _textBox.Text = value ?? string.Empty;
            }
            finally
            {
                _suppressTextChanged = false;
            }
        }
    }

    public event EventHandler? TextChanged;

    public int SelectionStart => _textBox.SelectionStart;

    public void Select(int start, int length)
    {
        var text = Text;
        start = Math.Clamp(start, 0, text.Length);
        length = Math.Clamp(length, 0, text.Length - start);
        _textBox.SelectionStart = start;
        _textBox.SelectionLength = length;
        FocusEditor();
    }

    public void Undo()
    {
        // TextBox supports undo via system command when focused.
        FocusEditor();
        _textBox.IsEnabled = false;
        _textBox.IsEnabled = true;
        FocusEditor();
    }

    public void Redo() => FocusEditor();

    public void Cut()
    {
        if (_textBox.SelectionLength <= 0)
        {
            return;
        }

        Copy();
        var start = _textBox.SelectionStart;
        var len = _textBox.SelectionLength;
        var current = Text;
        Text = current.Remove(start, len);
        Select(start, 0);
        TextChanged?.Invoke(this, EventArgs.Empty);
    }

    public void Copy()
    {
        if (string.IsNullOrEmpty(_textBox.SelectedText))
        {
            return;
        }

        var data = new DataPackage();
        data.SetText(_textBox.SelectedText);
        Clipboard.SetContent(data);
    }

    public void Paste() => _ = PasteAsync();

    private async Task PasteAsync()
    {
        try
        {
            var content = Clipboard.GetContent();
            if (!content.Contains(StandardDataFormats.Text))
            {
                return;
            }

            var text = await content.GetTextAsync();
            var start = _textBox.SelectionStart;
            var len = _textBox.SelectionLength;
            var current = Text;
            Text = current.Remove(start, len).Insert(start, text);
            Select(start + text.Length, 0);
            TextChanged?.Invoke(this, EventArgs.Empty);
        }
        catch
        {
            // Clipboard may be locked by another process.
        }
    }

    public void SelectAll()
    {
        _textBox.SelectAll();
        FocusEditor();
    }

    public bool WordWrap
    {
        get => _textBox.TextWrapping == TextWrapping.Wrap;
        set => _textBox.TextWrapping = value ? TextWrapping.Wrap : TextWrapping.NoWrap;
    }

    public double FontSize
    {
        get => _fontSize;
        set
        {
            _fontSize = Math.Clamp(value, 8, 72);
            _textBox.FontSize = _fontSize;
        }
    }

    public void SetLanguageMode(LanguageModeId mode) => _ = mode;

    public void FocusEditor() => _textBox.Focus(FocusState.Programmatic);
}
