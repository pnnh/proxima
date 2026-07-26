using System;
using CsTextEditor.Models;
using CsTextEditor.Services;
using Microsoft.UI.Dispatching;
using Microsoft.UI.Xaml;
using WinUIEditor;

namespace CsTextEditor.Editors;

/// <summary>
/// Phase B editor host using WinUIEdit (Scintilla) CodeEditorControl.
/// IME-safe: coalesces Modified → TextChanged and avoids re-entrancy during composition.
/// </summary>
public sealed class WinUiEditEditorAdapter : ICodeEditor
{
    private readonly CodeEditorControl _control;
    private readonly DispatcherQueueTimer? _changeCoalesceTimer;
    private double _fontSize = 14;
    private bool _suppressTextChanged;
    private bool _wordWrap;
    private bool _pendingTextChanged;

    public WinUiEditEditorAdapter()
    {
        _control = new CodeEditorControl
        {
            HorizontalAlignment = HorizontalAlignment.Stretch,
            VerticalAlignment = VerticalAlignment.Stretch
        };

        View = _control;

        // Coalesce Modified storms (IME composition fires many updates).
        var queue = DispatcherQueue.GetForCurrentThread();
        if (queue is not null)
        {
            _changeCoalesceTimer = queue.CreateTimer();
            _changeCoalesceTimer.Interval = TimeSpan.FromMilliseconds(100);
            _changeCoalesceTimer.IsRepeating = false;
            _changeCoalesceTimer.Tick += (_, _) =>
            {
                if (_pendingTextChanged && !_suppressTextChanged)
                {
                    _pendingTextChanged = false;
                    TextChanged?.Invoke(this, EventArgs.Empty);
                }
            };
        }

        _control.Loaded += OnLoaded;
    }

    private void OnLoaded(object sender, RoutedEventArgs e)
    {
        _control.Loaded -= OnLoaded;
        ConfigureIme();
        HookEditorEvents();
        ApplyWrap();
        ApplyZoom();
    }

    private void ConfigureIme()
    {
        if (_control.Editor is null)
        {
            return;
        }

        try
        {
            // Windowed IME avoids inline composition fighting Scintilla's buffer
            // (common source of caret jump / partial overwrite with CJK IMEs).
            // Enum name is WinUIEdit-specific; try known Scintilla mappings.
            _control.Editor.IMEInteraction = (IMEInteraction)0; // SC_IME_WINDOWED
        }
        catch
        {
            // Property may be unsupported on some builds; leave default.
        }
    }

    private void HookEditorEvents()
    {
        if (_control.Editor is null)
        {
            return;
        }

        _control.Editor.Modified += (_, _) =>
        {
            if (_suppressTextChanged)
            {
                return;
            }

            // Never call GetText/SetText/SetSel here — only signal that content may have changed.
            _pendingTextChanged = true;
            if (_changeCoalesceTimer is not null)
            {
                _changeCoalesceTimer.Stop();
                _changeCoalesceTimer.Start();
            }
            else
            {
                TextChanged?.Invoke(this, EventArgs.Empty);
            }
        };
    }

    private Editor Ed => _control.Editor
        ?? throw new InvalidOperationException("WinUIEdit Editor is not ready.");

    public FrameworkElement View { get; }

    public string Text
    {
        get => ReadTextSafe();
        set
        {
            if (_control.Editor is null)
            {
                _control.Loaded += (_, _) => WriteTextSafe(value);
                return;
            }

            WriteTextSafe(value);
        }
    }

    private string ReadTextSafe()
    {
        if (_control.Editor is null)
        {
            return string.Empty;
        }

        try
        {
            var length = _control.Editor.TextLength;
            if (length <= 0)
            {
                return string.Empty;
            }

            // Scintilla GetText: pass length of text only (some bindings include NUL separately).
            var text = _control.Editor.GetText(length);
            if (string.IsNullOrEmpty(text))
            {
                // Fallback: classic length+1 buffer request
                text = _control.Editor.GetText(length + 1) ?? string.Empty;
            }

            // Strip trailing NULs that some WinRT projections append.
            return text.TrimEnd('\0');
        }
        catch
        {
            return string.Empty;
        }
    }

    private void WriteTextSafe(string? value)
    {
        if (_control.Editor is null)
        {
            return;
        }

        _suppressTextChanged = true;
        _pendingTextChanged = false;
        _changeCoalesceTimer?.Stop();
        try
        {
            Ed.SetText(value ?? string.Empty);
        }
        finally
        {
            _suppressTextChanged = false;
        }
    }

    public event EventHandler? TextChanged;

    public int SelectionStart
    {
        get
        {
            if (_control.Editor is null)
            {
                return 0;
            }

            return (int)Math.Min(int.MaxValue, _control.Editor.SelectionStart);
        }
    }

    public void Select(int start, int length)
    {
        if (_control.Editor is null)
        {
            return;
        }

        var end = (long)start + length;
        Ed.SetSel(start, end);
        // Do not steal focus during programmatic select if already focused —
        // FocusEditor() mid-IME can cancel composition. Only focus when needed.
        if (!_control.FocusState.Equals(FocusState.Unfocused))
        {
            return;
        }

        FocusEditor();
    }

    public void Undo() => Ed.Undo();
    public void Redo() => Ed.Redo();
    public void Cut() => Ed.Cut();
    public void Copy() => Ed.Copy();
    public void Paste() => Ed.Paste();
    public void SelectAll() => Ed.SelectAll();

    public bool WordWrap
    {
        get => _wordWrap;
        set
        {
            _wordWrap = value;
            ApplyWrap();
        }
    }

    public double FontSize
    {
        get => _fontSize;
        set
        {
            _fontSize = Math.Clamp(value, 8, 72);
            ApplyZoom();
        }
    }

    public void SetLanguageMode(LanguageModeId mode)
    {
        var key = LanguageModeService.ToWinUiEditHighlightKey(mode);
        try
        {
            _control.HighlightingLanguage = key;
        }
        catch
        {
            try
            {
                _control.HighlightingLanguage = "plaintext";
            }
            catch
            {
                // Ignore unknown language keys on older control builds.
            }
        }
    }

    public void FocusEditor() => _control.Focus(FocusState.Programmatic);

    private void ApplyWrap()
    {
        if (_control.Editor is null)
        {
            return;
        }

        try
        {
            Ed.WrapMode = _wordWrap ? Wrap.Word : Wrap.None;
        }
        catch
        {
            // Enum name may differ across versions
        }
    }

    private void ApplyZoom()
    {
        if (_control.Editor is null)
        {
            return;
        }

        Ed.Zoom = (int)Math.Round(_fontSize - 14);
    }
}
