using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using CsTextEditor.Editors;
using CsTextEditor.Models;
using CsTextEditor.Services;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Windows.Storage;
using Windows.Storage.Pickers;
using WinRT.Interop;

namespace CsTextEditor;

public sealed partial class MainWindow : Window
{
    private readonly DocumentIOService _io = new();
    private readonly LanguageModeService _languages = new();
    private readonly FindService _find = new();
    private readonly MarkdownPreviewService _markdownPreview = new();

    private TextDocument _document = TextDocument.CreateUntitled();
    private ICodeEditor _editor = null!;
    private StorageFile? _storageFile;
    private bool _forceClose;
    private bool _previewEnabled;
    private DispatcherTimer? _previewTimer;
    private DispatcherTimer? _documentSyncTimer;

    /// <summary>
    /// Set environment variable CSTEXTEDITOR_FORCE_TEXTBOX=1 to force WinUI TextBox host
    /// (A/B for IME issues with WinUIEdit).
    /// </summary>
    private static bool ForceTextBoxHost =>
        string.Equals(Environment.GetEnvironmentVariable("CSTEXTEDITOR_FORCE_TEXTBOX"), "1", StringComparison.Ordinal);

    public MainWindow()
    {
        InitializeComponent();
        InitializeEditor();
        UpdateTitle();
        UpdateMarkdownPreviewMenuState();

        AppWindow.Closing += AppWindow_Closing;
    }

    private void InitializeEditor()
    {
        if (ForceTextBoxHost)
        {
            _editor = new PlainTextEditorAdapter();
            StatusText.Text = "Editor: TextBox (CSTEXTEDITOR_FORCE_TEXTBOX=1)";
        }
        else
        {
            try
            {
                _editor = new WinUiEditEditorAdapter();
                StatusText.Text = "Editor: WinUIEdit";
            }
            catch (Exception ex)
            {
                _editor = new PlainTextEditorAdapter();
                StatusText.Text = $"Editor: TextBox fallback ({ex.Message})";
            }
        }

        EditorHost.Child = _editor.View;
        _editor.Text = _document.Content;
        _editor.TextChanged += Editor_TextChanged;
        _editor.FocusEditor();
    }

    /// <summary>
    /// IME-safe: mark dirty and debounce full buffer read.
    /// Never call GetText/SetText/SetSel synchronously on every keystroke.
    /// </summary>
    private void Editor_TextChanged(object? sender, EventArgs e)
    {
        _document.MarkDirty();
        UpdateTitle();
        ScheduleDocumentSync();
        SchedulePreviewRefresh();
    }

    private void ScheduleDocumentSync()
    {
        _documentSyncTimer ??= new DispatcherTimer
        {
            Interval = TimeSpan.FromMilliseconds(120)
        };
        _documentSyncTimer.Stop();
        _documentSyncTimer.Tick -= DocumentSyncTimer_Tick;
        _documentSyncTimer.Tick += DocumentSyncTimer_Tick;
        _documentSyncTimer.Start();
    }

    private void DocumentSyncTimer_Tick(object? sender, object e)
    {
        _documentSyncTimer?.Stop();
        // Idle snapshot only — composition should have settled after debounce.
        _document.Content = _editor.Text;
    }

    /// <summary>
    /// Always flush live editor buffer before save / discard prompts / preview.
    /// </summary>
    private void SyncDocumentFromEditor()
    {
        _documentSyncTimer?.Stop();
        _document.Content = _editor.Text;
    }

    private void UpdateTitle()
    {
        var dirty = _document.IsDirty ? "*" : string.Empty;
        Title = $"{dirty}{_document.DisplayName} - CsTextEditor";
    }

    private void SetStatus(string message) => StatusText.Text = message;

    private async void AppWindow_Closing(AppWindow sender, AppWindowClosingEventArgs args)
    {
        if (_forceClose)
        {
            return;
        }

        args.Cancel = true;
        if (!await EnsureCanDiscardAsync())
        {
            return;
        }

        _forceClose = true;
        Close();
    }

    private async Task<bool> EnsureCanDiscardAsync()
    {
        if (!_document.IsDirty)
        {
            return true;
        }

        var choice = await PromptUnsavedChangesAsync();
        switch (choice)
        {
            case UnsavedChoice.Save:
                return await SaveAsync();
            case UnsavedChoice.DontSave:
                return true;
            default:
                return false;
        }
    }

    private enum UnsavedChoice
    {
        Save,
        DontSave,
        Cancel
    }

    private async Task<UnsavedChoice> PromptUnsavedChangesAsync()
    {
        var dialog = new ContentDialog
        {
            Title = "CsTextEditor",
            Content = $"Do you want to save changes to {_document.DisplayName}?",
            PrimaryButtonText = "Save",
            SecondaryButtonText = "Don't Save",
            CloseButtonText = "Cancel",
            DefaultButton = ContentDialogButton.Primary,
            XamlRoot = Content.XamlRoot
        };

        var result = await dialog.ShowAsync();
        return result switch
        {
            ContentDialogResult.Primary => UnsavedChoice.Save,
            ContentDialogResult.Secondary => UnsavedChoice.DontSave,
            _ => UnsavedChoice.Cancel
        };
    }

    private async Task ShowErrorAsync(string message)
    {
        var dialog = new ContentDialog
        {
            Title = "Error",
            Content = message,
            CloseButtonText = "OK",
            XamlRoot = Content.XamlRoot
        };
        await dialog.ShowAsync();
    }

    private void ApplyDocumentToEditor(bool markClean)
    {
        _editor.Text = _document.Content;
        _editor.SetLanguageMode(_document.LanguageMode);
        if (markClean)
        {
            _document.MarkClean();
        }

        UpdateTitle();
        UpdateMarkdownPreviewMenuState();
        if (_previewEnabled && _document.LanguageMode != LanguageModeId.Markdown)
        {
            SetPreviewVisible(false);
        }

        SchedulePreviewRefresh();
    }

    private void NewDocument()
    {
        _document = TextDocument.CreateUntitled();
        _storageFile = null;
        ApplyDocumentToEditor(markClean: true);
        SetStatus("New document");
    }

    private async void NewMenuItem_Click(object sender, RoutedEventArgs e)
    {
        if (!await EnsureCanDiscardAsync())
        {
            return;
        }

        NewDocument();
    }

    private async void OpenMenuItem_Click(object sender, RoutedEventArgs e)
    {
        if (!await EnsureCanDiscardAsync())
        {
            return;
        }

        var picker = new FileOpenPicker();
        InitializePicker(picker);
        picker.ViewMode = PickerViewMode.List;
        picker.SuggestedStartLocation = PickerLocationId.DocumentsLibrary;
        picker.FileTypeFilter.Add("*");
        picker.FileTypeFilter.Add(".txt");
        picker.FileTypeFilter.Add(".cs");
        picker.FileTypeFilter.Add(".md");
        picker.FileTypeFilter.Add(".json");
        picker.FileTypeFilter.Add(".py");
        picker.FileTypeFilter.Add(".js");
        picker.FileTypeFilter.Add(".ts");
        picker.FileTypeFilter.Add(".xml");
        picker.FileTypeFilter.Add(".html");
        picker.FileTypeFilter.Add(".cpp");
        picker.FileTypeFilter.Add(".h");

        StorageFile? file;
        try
        {
            file = await picker.PickSingleFileAsync();
        }
        catch (Exception ex)
        {
            await ShowErrorAsync(ex.Message);
            return;
        }

        if (file is null)
        {
            return;
        }

        var result = await _io.LoadAsync(file);
        if (result.Status != DocumentIoStatus.Success)
        {
            await ShowErrorAsync(result.ErrorMessage ?? "Failed to open file.");
            return;
        }

        var mode = _languages.FromPath(file.Name);
        _document.ApplyLoaded(file.Path, file.Name, result.Content ?? string.Empty, mode, result.HasBom);
        _storageFile = file;
        ApplyDocumentToEditor(markClean: true);
        SetStatus($"Opened {file.Name}");
    }

    private async void SaveMenuItem_Click(object sender, RoutedEventArgs e) => await SaveAsync();

    private async void SaveAsMenuItem_Click(object sender, RoutedEventArgs e) => await SaveAsAsync();

    private async Task<bool> SaveAsync()
    {
        SyncDocumentFromEditor();
        if (_storageFile is null)
        {
            return await SaveAsAsync();
        }

        var result = await _io.SaveAsync(_storageFile, _document.Content, writeBom: _document.HasBom);
        if (result.Status != DocumentIoStatus.Success)
        {
            await ShowErrorAsync(result.ErrorMessage ?? "Failed to save file.");
            return false;
        }

        _document.MarkClean();
        UpdateTitle();
        SetStatus($"Saved {_document.DisplayName}");
        return true;
    }

    private async Task<bool> SaveAsAsync()
    {
        SyncDocumentFromEditor();

        var picker = new FileSavePicker();
        InitializePicker(picker);
        picker.SuggestedStartLocation = PickerLocationId.DocumentsLibrary;
        picker.SuggestedFileName = _document.DisplayName == "Untitled" ? "Untitled.txt" : _document.DisplayName;
        picker.FileTypeChoices.Add("Text document", new List<string> { ".txt" });
        picker.FileTypeChoices.Add("C# source", new List<string> { ".cs" });
        picker.FileTypeChoices.Add("Markdown", new List<string> { ".md" });
        picker.FileTypeChoices.Add("JSON", new List<string> { ".json" });
        picker.FileTypeChoices.Add("All files", new List<string> { "." });

        StorageFile? file;
        try
        {
            file = await picker.PickSaveFileAsync();
        }
        catch (Exception ex)
        {
            await ShowErrorAsync(ex.Message);
            return false;
        }

        if (file is null)
        {
            return false;
        }

        var result = await _io.SaveAsync(file, _document.Content, writeBom: false);
        if (result.Status != DocumentIoStatus.Success)
        {
            await ShowErrorAsync(result.ErrorMessage ?? "Failed to save file.");
            return false;
        }

        _storageFile = file;
        var mode = _languages.FromPath(file.Name);
        _document.FilePath = file.Path;
        _document.DisplayName = file.Name;
        _document.LanguageMode = mode;
        _document.HasBom = false;
        _document.MarkClean();
        _editor.SetLanguageMode(mode);
        UpdateTitle();
        UpdateMarkdownPreviewMenuState();
        SetStatus($"Saved {file.Name}");
        return true;
    }

    private void InitializePicker(object picker)
    {
        var hwnd = WindowNative.GetWindowHandle(this);
        InitializeWithWindow.Initialize(picker, hwnd);
    }

    private async void ExitMenuItem_Click(object sender, RoutedEventArgs e)
    {
        if (!await EnsureCanDiscardAsync())
        {
            return;
        }

        _forceClose = true;
        Close();
    }

    private void UndoMenuItem_Click(object sender, RoutedEventArgs e) => _editor.Undo();
    private void RedoMenuItem_Click(object sender, RoutedEventArgs e) => _editor.Redo();
    private void CutMenuItem_Click(object sender, RoutedEventArgs e) => _editor.Cut();
    private void CopyMenuItem_Click(object sender, RoutedEventArgs e) => _editor.Copy();
    private void PasteMenuItem_Click(object sender, RoutedEventArgs e) => _editor.Paste();
    private void SelectAllMenuItem_Click(object sender, RoutedEventArgs e) => _editor.SelectAll();

    private void FindMenuItem_Click(object sender, RoutedEventArgs e)
    {
        FindBar.Visibility = Visibility.Visible;
        FindQueryBox.Focus(FocusState.Programmatic);
    }

    private void FindClose_Click(object sender, RoutedEventArgs e) => FindBar.Visibility = Visibility.Collapsed;

    private void FindQueryBox_KeyDown(object sender, KeyRoutedEventArgs e)
    {
        if (e.Key == Windows.System.VirtualKey.Enter)
        {
            FindNextMenuItem_Click(sender, e);
            e.Handled = true;
        }
        else if (e.Key == Windows.System.VirtualKey.Escape)
        {
            FindBar.Visibility = Visibility.Collapsed;
            e.Handled = true;
        }
    }

    private void FindNextMenuItem_Click(object sender, RoutedEventArgs e)
    {
        var query = FindQueryBox.Text ?? string.Empty;
        if (string.IsNullOrEmpty(query))
        {
            FindMenuItem_Click(sender, e);
            return;
        }

        var text = _editor.Text;
        var from = _editor.SelectionStart + 1;
        var match = _find.FindNext(text, query, from, wrap: true);
        if (match is null)
        {
            SetStatus("Not found");
            return;
        }

        _editor.Select(match.Value.Start, match.Value.Length);
        SetStatus($"Found at {match.Value.Start}");
    }

    private void FindPreviousMenuItem_Click(object sender, RoutedEventArgs e)
    {
        var query = FindQueryBox.Text ?? string.Empty;
        if (string.IsNullOrEmpty(query))
        {
            FindMenuItem_Click(sender, e);
            return;
        }

        var text = _editor.Text;
        var from = _editor.SelectionStart;
        var match = _find.FindPrevious(text, query, from, wrap: true);
        if (match is null)
        {
            SetStatus("Not found");
            return;
        }

        _editor.Select(match.Value.Start, match.Value.Length);
        SetStatus($"Found at {match.Value.Start}");
    }

    private void WordWrapMenuItem_Click(object sender, RoutedEventArgs e)
    {
        _editor.WordWrap = WordWrapMenuItem.IsChecked;
        SetStatus(WordWrapMenuItem.IsChecked ? "Word wrap on" : "Word wrap off");
    }

    private void ZoomInMenuItem_Click(object sender, RoutedEventArgs e)
    {
        _editor.FontSize += 1;
        SetStatus($"Font size {_editor.FontSize:0}");
    }

    private void ZoomOutMenuItem_Click(object sender, RoutedEventArgs e)
    {
        _editor.FontSize -= 1;
        SetStatus($"Font size {_editor.FontSize:0}");
    }

    private void ZoomResetMenuItem_Click(object sender, RoutedEventArgs e)
    {
        _editor.FontSize = 14;
        SetStatus("Font size reset");
    }

    private void UpdateMarkdownPreviewMenuState()
    {
        MarkdownPreviewMenuItem.IsEnabled = _document.LanguageMode == LanguageModeId.Markdown;
        if (!MarkdownPreviewMenuItem.IsEnabled)
        {
            MarkdownPreviewMenuItem.IsChecked = false;
        }
    }

    private void MarkdownPreviewMenuItem_Click(object sender, RoutedEventArgs e)
    {
        if (_document.LanguageMode != LanguageModeId.Markdown)
        {
            MarkdownPreviewMenuItem.IsChecked = false;
            return;
        }

        SetPreviewVisible(MarkdownPreviewMenuItem.IsChecked);
    }

    private void SetPreviewVisible(bool visible)
    {
        _previewEnabled = visible;
        MarkdownPreviewMenuItem.IsChecked = visible;
        PreviewHost.Visibility = visible ? Visibility.Visible : Visibility.Collapsed;
        PreviewColumn.Width = visible ? new GridLength(1, GridUnitType.Star) : new GridLength(0);
        EditorColumn.Width = new GridLength(1, GridUnitType.Star);
        if (visible)
        {
            SchedulePreviewRefresh(immediate: true);
        }
    }

    private void SchedulePreviewRefresh(bool immediate = false)
    {
        if (!_previewEnabled || _document.LanguageMode != LanguageModeId.Markdown)
        {
            return;
        }

        _previewTimer ??= new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(400) };
        _previewTimer.Stop();
        _previewTimer.Tick -= PreviewTimer_Tick;
        if (immediate)
        {
            _ = RefreshPreviewAsync();
            return;
        }

        _previewTimer.Tick += PreviewTimer_Tick;
        _previewTimer.Start();
    }

    private void PreviewTimer_Tick(object? sender, object e)
    {
        _previewTimer?.Stop();
        _ = RefreshPreviewAsync();
    }

    private async Task RefreshPreviewAsync()
    {
        try
        {
            SyncDocumentFromEditor();
            var html = _markdownPreview.ToHtmlDocument(_document.Content);
            await MarkdownWebView.EnsureCoreWebView2Async();
            MarkdownWebView.NavigateToString(html);
        }
        catch (Exception ex)
        {
            SetStatus($"Preview error: {ex.Message}");
        }
    }
}
