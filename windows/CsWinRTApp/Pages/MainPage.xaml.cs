using CsWinRTApp.Helpers;
using CsWinRTApp.Models;
using CsWinRTApp.Pages;
using Microsoft.UI;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;
using Microsoft.UI.Xaml.Data;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Media.Animation;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices.WindowsRuntime;
using System.Threading.Tasks;
using Windows.ApplicationModel;
using Windows.Foundation;
using Windows.Foundation.Collections;
using Windows.Storage;
using Windows.Storage.Pickers;
using Windows.Storage.Search;
using CsWinRTApp.Services;

namespace CsWinRTApp
{
    public sealed partial class MainPage : Page
    {
        public ObservableCollection<GeFileView> FilesCollection { get; } = new();
        public ObservableCollection<FolderItem> FolderHistory { get; } = new();
        private FileService _fileService = new FileService();
        private FolderHistoryService _folderHistoryService = new FolderHistoryService();
        private string _currentDirectory = string.Empty;
        private string _rootDirectory = string.Empty;
        private bool _isGridView = true;
        private bool _showHiddenFiles = false;
        private bool _showExcludedFiles = true;
        private bool _isResizing = false;
        private double _startX = 0;
        private double _startWidth = 0;
        private const double MinSidebarWidth = 256;
        private const double MaxSidebarWidth = 512;

        private double _modifiedColumnWidth = 150;
        private double _typeColumnWidth = 100;
        private bool _isColumnResizing = false;
        private int _resizingColumnIndex = -1;
        private double _columnResizeStartX = 0;
        private double _columnResizeStartWidth = 0;
        private const double MinColumnWidth = 50;

        private GeFileView? _contextMenuTargetItem;

        public MainPage()
        {
            System.Diagnostics.Debug.WriteLine("=== MainPage Constructor START ===");

            try
            {
                System.Diagnostics.Debug.WriteLine("MainPage.InitializeComponent() starting...");
                this.InitializeComponent();
                System.Diagnostics.Debug.WriteLine("MainPage.InitializeComponent() completed");

                System.Diagnostics.Debug.WriteLine("UpdateViewModeButtons() starting...");
                UpdateViewModeButtons();
                System.Diagnostics.Debug.WriteLine("UpdateViewModeButtons() completed");

                System.Diagnostics.Debug.WriteLine("InitializeAsync() starting...");
                _ = InitializeAsync();
                System.Diagnostics.Debug.WriteLine("InitializeAsync() dispatched");
            }
            catch (Exception ex)
            {
                System.Diagnostics.Debug.WriteLine($"ERROR in MainPage constructor: {ex.GetType().Name}");
                System.Diagnostics.Debug.WriteLine($"Message: {ex.Message}");
                System.Diagnostics.Debug.WriteLine($"StackTrace: {ex.StackTrace}");
                throw;
            }

            System.Diagnostics.Debug.WriteLine("=== MainPage Constructor END ===");
        }

        private async Task InitializeAsync()
        {
            await LoadFolderHistoryAsync();
            await LoadFilesAsync(null);
        }

        private async Task LoadFolderHistoryAsync()
        {
            try
            {
                var folders = await _folderHistoryService.GetAllFoldersAsync();
                FolderHistory.Clear();
                foreach (var folder in folders)
                {
                    // 检查文件夹是否仍然存在
                    if (Directory.Exists(folder))
                    {
                        FolderHistory.Add(new FolderItem(folder));
                    }
                    else
                    {
                        // 如果文件夹不存在，从数据库中移除
                        await _folderHistoryService.RemoveFolderAsync(folder);
                    }
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error loading folder history: {ex.Message}");
            }
        }

        private void SettingsButton_Click(object sender, RoutedEventArgs e)
        {
            this.Frame.Navigate(typeof(Pages.SettingsPage));
        }

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if (!string.IsNullOrEmpty(_currentDirectory) && _currentDirectory != _rootDirectory)
            {
                try
                {
                    var parentDir = Directory.GetParent(_currentDirectory);
                    if (parentDir != null && !string.IsNullOrEmpty(parentDir.FullName))
                    {
                        _ = NavigateToDirectoryAsync(parentDir.FullName);
                    }
                }
                catch (Exception ex)
                {
                    StatusBarText.Text = $"错误: 无法返回上一级 - {ex.Message}";
                }
            }
        }

        private void UpButton_Click(object sender, RoutedEventArgs e)
        {
            if (!string.IsNullOrEmpty(_currentDirectory))
            {
                try
                {
                    var parentDir = Directory.GetParent(_currentDirectory);
                    if (parentDir != null && !string.IsNullOrEmpty(parentDir.FullName))
                    {
                        // 检查是否超出根目录
                        if (string.IsNullOrEmpty(_rootDirectory) ||
                            parentDir.FullName.StartsWith(_rootDirectory, StringComparison.OrdinalIgnoreCase))
                        {
                            _ = NavigateToDirectoryAsync(parentDir.FullName);
                        }
                    }
                }
                catch (Exception ex)
                {
                    StatusBarText.Text = $"错误: 无法进入上级目录 - {ex.Message}";
                }
            }
        }

        private void GridViewButton_Click(object sender, RoutedEventArgs e)
        {
            _isGridView = true;
            FileGridView.Visibility = Visibility.Visible;
            FileListView.Visibility = Visibility.Collapsed;
            ListViewHeader.Visibility = Visibility.Collapsed;
            UpdateViewModeButtons();
        }

        private void ListViewButton_Click(object sender, RoutedEventArgs e)
        {
            _isGridView = false;
            FileGridView.Visibility = Visibility.Collapsed;
            FileListView.Visibility = Visibility.Visible;
            ListViewHeader.Visibility = Visibility.Visible;
            UpdateViewModeButtons();
        }

        private void UpdateViewModeButtons()
        {
            GridViewButton.IsEnabled = !_isGridView;
            ListViewButton.IsEnabled = _isGridView;
        }

        private async void ShowHiddenFilesButton_Click(object sender, RoutedEventArgs e)
        {
            _showHiddenFiles = ShowHiddenFilesButton.IsChecked ?? false;

            // 重新加载当前目录
            if (!string.IsNullOrEmpty(_currentDirectory))
            {
                FilesCollection.Clear();
                await LoadFilesAsync(_currentDirectory);
            }
        }

        private async void ShowExcludedFilesButton_Click(object sender, RoutedEventArgs e)
        {
            _showExcludedFiles = ShowExcludedFilesButton.IsChecked ?? true;

            // 重新加载当前目录
            if (!string.IsNullOrEmpty(_currentDirectory))
            {
                FilesCollection.Clear();
                await LoadFilesAsync(_currentDirectory);
            }
        }

        private async void FolderHistoryListView_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (FolderHistoryListView.SelectedItem is FolderItem folderItem)
            {
                if (Directory.Exists(folderItem.FullPath))
                {
                    FilesCollection.Clear();
                    _rootDirectory = folderItem.FullPath;
                    await LoadFilesAsync(folderItem.FullPath);

                    // 更新访问时间
                    await _folderHistoryService.AddOrUpdateFolderAsync(folderItem.FullPath);
                }
                else
                {
                    StatusBarText.Text = $"错误: 文件夹不存在 - {folderItem.FullPath}";
                    // 从历史记录中移除
                    await _folderHistoryService.RemoveFolderAsync(folderItem.FullPath);
                    await LoadFolderHistoryAsync();
                }
            }
        }

        private void UpdateBackButtonState()
        {
            // 如果当前目录为空或等于根目录，禁用返回按钮
            if (string.IsNullOrEmpty(_currentDirectory) ||
                string.IsNullOrEmpty(_rootDirectory) ||
                _currentDirectory == _rootDirectory)
            {
                BackButton.IsEnabled = false;
            }
            else
            {
                // 检查是否有父目录
                try
                {
                    var parentDir = Directory.GetParent(_currentDirectory);
                    BackButton.IsEnabled = (parentDir != null && !string.IsNullOrEmpty(parentDir.FullName));
                }
                catch
                {
                    BackButton.IsEnabled = false;
                }
            }

            // 更新上级按钮状态
            UpdateUpButtonState();
        }

        private void UpdateUpButtonState()
        {
            // 检查当前目录是否有父目录，且父目录在根目录范围内
            if (string.IsNullOrEmpty(_currentDirectory))
            {
                UpButton.IsEnabled = false;
                return;
            }

            try
            {
                var parentDir = Directory.GetParent(_currentDirectory);
                if (parentDir == null || string.IsNullOrEmpty(parentDir.FullName))
                {
                    UpButton.IsEnabled = false;
                    return;
                }

                // 如果有根目录限制，检查父目录是否在根目录范围内
                if (!string.IsNullOrEmpty(_rootDirectory))
                {
                    UpButton.IsEnabled = parentDir.FullName.StartsWith(_rootDirectory, StringComparison.OrdinalIgnoreCase) ||
                                        parentDir.FullName.Equals(_rootDirectory, StringComparison.OrdinalIgnoreCase);
                }
                else
                {
                    UpButton.IsEnabled = true;
                }
            }
            catch
            {
                UpButton.IsEnabled = false;
            }
        }

        private void FileGridView_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (FileGridView.SelectedItem is GeFileView selectedFile)
            {
                StatusBarText.Text = LocalizationHelper.GetFormattedString("Status_Selected", selectedFile.FileInfo.FilePath);
            }
            else
            {
                UpdateStatusBar();
            }
        }

        private void FileListView_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (FileListView.SelectedItem is GeFileView selectedFile)
            {
                StatusBarText.Text = LocalizationHelper.GetFormattedString("Status_Selected", selectedFile.FileInfo.FilePath);
            }
            else
            {
                UpdateStatusBar();
            }
        }

        private void UpdateStatusBar()
        {
            if (!string.IsNullOrEmpty(_currentDirectory))
            {
                StatusBarText.Text = LocalizationHelper.GetFormattedString("Status_CurrentLocation", _currentDirectory);
            }
            else
            {
                StatusBarText.Text = LocalizationHelper.GetString("Status_Ready");
            }

            UpdateBackButtonState();
        }

        private void FileContainer_DoubleTapped(object sender, DoubleTappedRoutedEventArgs e)
        {
            if (sender is Border border && border.Tag is GeFileView fileView)
            {
                if (fileView.FileInfo.IsDirectory)
                {
                    _ = NavigateToDirectoryAsync(fileView.FileInfo.FilePath);
                }
                else
                {
                    Frame.Navigate(typeof(Page2), fileView.FileInfo, new SuppressNavigationTransitionInfo());
                }
            }
        }

        private void ListItemContainer_DoubleTapped(object sender, DoubleTappedRoutedEventArgs e)
        {
            if (sender is Grid grid && grid.DataContext is GeFileView fileView)
            {
                if (fileView.FileInfo.IsDirectory)
                {
                    _ = NavigateToDirectoryAsync(fileView.FileInfo.FilePath);
                }
                else
                {
                    Frame.Navigate(typeof(Page2), fileView.FileInfo, new SuppressNavigationTransitionInfo());
                }
            }
        }

        private void FileListView_DoubleTapped(object sender, DoubleTappedRoutedEventArgs e)
        {
            if (FileListView.SelectedItem is GeFileView fileView)
            {
                if (fileView.FileInfo.IsDirectory)
                {
                    _ = NavigateToDirectoryAsync(fileView.FileInfo.FilePath);
                }
                else
                {
                    Frame.Navigate(typeof(Page2), fileView.FileInfo, new SuppressNavigationTransitionInfo());
                }
            }
        }

        private async Task NavigateToDirectoryAsync(string directoryPath)
        {
            try
            {
                FilesCollection.Clear();
                _currentDirectory = directoryPath;
                await LoadFilesAsync(directoryPath);
                // LoadFilesAsync 内部会调用 UpdateStatusBar，所以这里不需要再调用
            }
            catch (Exception ex)
            {
                StatusBarText.Text = $"错误: 无法打开文件夹 - {ex.Message}";
            }
        }

        private void FileGridView_ItemClick(object sender, ItemClickEventArgs e)
        {
            // 单击仅选中，双击才打开预览（见 FileContainer_DoubleTapped）
        }

        private void FileListView_ItemClick(object sender, ItemClickEventArgs e)
        {
            // 单击仅选中，双击才打开预览（见 FileListView_DoubleTapped）
        }

        private async Task LoadFilesAsync(string fileDir)
        {
            IReadOnlyList<StorageFile> filesList;

            if (string.IsNullOrEmpty(fileDir))
            {
                //imageDir = "Assets\\Images";

                //var appFolder = Package.Current.InstalledLocation;
                //var samplesFolder = await appFolder.GetFolderAsync(imageDir);  // Adjust path as needed
                //var queryOptions = new QueryOptions(CommonFileQuery.OrderByName, new[]
                //{
                //    ".jpg", ".jpeg", ".png", ".gif", ".bmp"
                //});
                //var query = samplesFolder.CreateFileQueryWithOptions(queryOptions);
                //filesList = await query.GetFilesAsync();

                //foreach (var file in filesList)
                //{
                //    var fileInfo = new GeFileInfo
                //    {
                //        FilePath = file.Path,
                //        IsDirectory = false
                //    };
                //    FilesCollection.Add(new GeFileView(fileInfo));
                //}

                //_currentDirectory = samplesFolder.Path;
                //throw new InvalidOperationException("初始目录未指定");
                return;
            }

            var list = await _fileService.LoadFilesAsync(fileDir, DispatcherQueue, _showHiddenFiles, _showExcludedFiles);
            foreach (var file in list)
            {
                FilesCollection.Add(new GeFileView(file));
            }

            _currentDirectory = fileDir;


            UpdateStatusBar();
        }


        private async Task SelectAndProcessDirectoryAsync()
        {
            // Create and configure the FolderPicker
            var folderPicker = new FolderPicker();
            folderPicker.SuggestedStartLocation = PickerLocationId.Downloads; // Optional: Start in Pictures folder
            folderPicker.FileTypeFilter.Add("*"); // Required for FolderPicker, but doesn't affect folder selection

            var windowId = this.XamlRoot.ContentIslandEnvironment.AppWindowId; // 'this' refers to the Page
            var hWnd = Win32Interop.GetWindowFromWindowId(windowId);
            // Initialize the picker with the current window handle (required for WinUI3)
            WinRT.Interop.InitializeWithWindow.Initialize(folderPicker, hWnd);

            // Show the picker and get the selected folder
            StorageFolder selectedFolder = await folderPicker.PickSingleFolderAsync();

            if (selectedFolder != null)
            {
                // Print the full path of the selected directory to the console
                Console.WriteLine($"Selected directory: {selectedFolder.Path}");

                FilesCollection.Clear();
                // 重置根目录
                _rootDirectory = selectedFolder.Path;

                // 保存到历史记录
                await _folderHistoryService.AddOrUpdateFolderAsync(selectedFolder.Path);
                await LoadFolderHistoryAsync();

                // Call the function to traverse and print files
                await LoadFilesAsync(selectedFolder.Path);
            }
            else
            {
                Console.WriteLine("No directory selected.");
            }
        }

        private async void FileGridView_ContainerContentChanging(ListViewBase sender, ContainerContentChangingEventArgs args)
        {
            if (args.Phase == 0)
            {
                args.RegisterUpdateCallback(LoadFile);
                args.Handled = true;
            }
        }

        private async void FileListView_ContainerContentChanging(ListViewBase sender, ContainerContentChangingEventArgs args)
        {
            if (args.Phase == 0)
            {
                args.RegisterUpdateCallback(LoadListViewFile);
                args.Handled = true;
            }
        }

        /// <summary>
        /// 加载单张文件的缩略图或图标，并设置文件名显示。
        /// </summary>
        /// <param name="sender"></param>
        /// <param name="args"></param>
        private async void LoadFile(ListViewBase sender, ContainerContentChangingEventArgs args)
        {
            if (args.Phase != 1)
            {
                return;
            }

            var item = args.Item as GeFileView;
            if (item == null) return;
            var ctrBorder = args.ItemContainer.ContentTemplateRoot as Border;
            if (ctrBorder == null) return;

            // 设置 Border 的 Tag 为数据项，以便在 DoubleTapped 事件中访问
            ctrBorder.Tag = item;

            if (item.FileInfo.IsDirectory)
            {
                var stackPanel = new StackPanel
                {
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    Spacing = 4
                };

                var folderIcon = new FontIcon
                {
                    Glyph = "\uE8B7",
                    FontSize = 48,
                    HorizontalAlignment = HorizontalAlignment.Center
                };

                var folderName = new TextBlock
                {
                    Text = Path.GetFileName(item.FileInfo.FilePath),
                    HorizontalAlignment = HorizontalAlignment.Center,
                    TextWrapping = TextWrapping.NoWrap,
                    TextTrimming = TextTrimming.CharacterEllipsis,
                    TextAlignment = TextAlignment.Center,
                    MaxWidth = 150
                };

                stackPanel.Children.Add(folderIcon);
                stackPanel.Children.Add(folderName);
                ctrBorder.Child = stackPanel;
                ToolTipService.SetToolTip(ctrBorder, Path.GetFileName(item.FileInfo.FilePath));
            }
            else if (_fileService.IsImageFile(item.FileInfo.FilePath))
            {
                var thumbnail = await ImageService.GetThumbnailAsync(item.FileInfo);

                // 如果缩略图为null（例如WebP文件），显示图片图标
                if (thumbnail == null)
                {
                    var stackPanel = new StackPanel
                    {
                        HorizontalAlignment = HorizontalAlignment.Center,
                        VerticalAlignment = VerticalAlignment.Center,
                        Spacing = 4
                    };

                    var imageIcon = new FontIcon
                    {
                        Glyph = "\uEB9F", // 图片图标
                        FontSize = 48,
                        HorizontalAlignment = HorizontalAlignment.Center
                    };

                    var imgNameGrid = new Grid { MaxWidth = 150, HorizontalAlignment = HorizontalAlignment.Center };
                    imgNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
                    imgNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Auto) });
                    var imgBaseName = new TextBlock
                    {
                        Text = Path.GetFileNameWithoutExtension(item.FileInfo.FilePath),
                        TextTrimming = TextTrimming.CharacterEllipsis,
                        TextWrapping = TextWrapping.NoWrap
                    };
                    Grid.SetColumn(imgBaseName, 0);
                    var imgExtName = new TextBlock { Text = Path.GetExtension(item.FileInfo.FilePath) };
                    Grid.SetColumn(imgExtName, 1);
                    imgNameGrid.Children.Add(imgBaseName);
                    imgNameGrid.Children.Add(imgExtName);

                    stackPanel.Children.Add(imageIcon);
                    stackPanel.Children.Add(imgNameGrid);
                    ctrBorder.Child = stackPanel;
                    ToolTipService.SetToolTip(ctrBorder, Path.GetFileName(item.FileInfo.FilePath));
                }
                else
                {
                    var imgCardGrid = new Grid();
                    imgCardGrid.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
                    imgCardGrid.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });

                    var ctrFile = new Image
                    {
                        Source = thumbnail,
                        Stretch = Stretch.UniformToFill,
                        HorizontalAlignment = HorizontalAlignment.Stretch,
                        VerticalAlignment = VerticalAlignment.Stretch
                    };
                    Grid.SetRow(ctrFile, 0);

                    var thumbNameGrid = new Grid { MaxWidth = 150, HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(4, 2, 4, 2) };
                    thumbNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
                    thumbNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Auto) });
                    var thumbBaseName = new TextBlock
                    {
                        Text = Path.GetFileNameWithoutExtension(item.FileInfo.FilePath),
                        TextTrimming = TextTrimming.CharacterEllipsis,
                        TextWrapping = TextWrapping.NoWrap
                    };
                    Grid.SetColumn(thumbBaseName, 0);
                    var thumbExtName = new TextBlock { Text = Path.GetExtension(item.FileInfo.FilePath) };
                    Grid.SetColumn(thumbExtName, 1);
                    thumbNameGrid.Children.Add(thumbBaseName);
                    thumbNameGrid.Children.Add(thumbExtName);
                    Grid.SetRow(thumbNameGrid, 1);

                    imgCardGrid.Children.Add(ctrFile);
                    imgCardGrid.Children.Add(thumbNameGrid);
                    ctrBorder.Child = imgCardGrid;
                    ToolTipService.SetToolTip(ctrBorder, Path.GetFileName(item.FileInfo.FilePath));
                }
            }
            else
            {
                var otherStackPanel = new StackPanel
                {
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    Spacing = 4
                };

                var fileIcon = new FontIcon
                {
                    Glyph = "\uE8A5",
                    FontSize = 48,
                    HorizontalAlignment = HorizontalAlignment.Center
                };

                var otherNameGrid = new Grid { MaxWidth = 150, HorizontalAlignment = HorizontalAlignment.Center };
                otherNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
                otherNameGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Auto) });
                var otherBaseName = new TextBlock
                {
                    Text = Path.GetFileNameWithoutExtension(item.FileInfo.FilePath),
                    TextTrimming = TextTrimming.CharacterEllipsis,
                    TextWrapping = TextWrapping.NoWrap
                };
                Grid.SetColumn(otherBaseName, 0);
                var otherExtName = new TextBlock { Text = Path.GetExtension(item.FileInfo.FilePath) };
                Grid.SetColumn(otherExtName, 1);
                otherNameGrid.Children.Add(otherBaseName);
                otherNameGrid.Children.Add(otherExtName);

                otherStackPanel.Children.Add(fileIcon);
                otherStackPanel.Children.Add(otherNameGrid);
                ctrBorder.Child = otherStackPanel;
                ToolTipService.SetToolTip(ctrBorder, Path.GetFileName(item.FileInfo.FilePath));
            }
        }

        private async void LoadListViewFile(ListViewBase sender, ContainerContentChangingEventArgs args)
        {
            if (args.Phase != 1)
            {
                return;
            }

            var item = args.Item as GeFileView;
            if (item == null) return;

            var grid = args.ItemContainer.ContentTemplateRoot as Grid;
            if (grid == null) return;

            // 缩进与最小宽度（支持水平滚动）
            double indent = item.TreeLevel * 20.0;
            grid.Padding = new Thickness(4 + indent, 4, 8, 4);
            args.ItemContainer.MinWidth = FileListView.ActualWidth + indent;

            var nameGrid = grid.Children[0] as Grid;
            var treeToggleBtn = nameGrid?.FindName("TreeToggleButton") as Button;
            var iconContainer = nameGrid?.FindName("ListIconContainer") as Border;
            var fileNameText = nameGrid?.FindName("ListFileName") as TextBlock;
            var fileModifiedText = grid.FindName("ListFileModified") as TextBlock;
            var fileTypeText = grid.FindName("ListFileType") as TextBlock;

            if (fileModifiedText != null)
            {
                fileModifiedText.Text = item.LastModifiedDisplay;
            }

            SyncItemColumnWidths(grid);

            if (fileNameText != null)
            {
                fileNameText.Text = Path.GetFileName(item.FileInfo.FilePath);
            }

            if (item.FileInfo.IsDirectory)
            {
                // 显示展开/折叠三角按钮
                if (treeToggleBtn != null)
                {
                    treeToggleBtn.Visibility = Visibility.Visible;
                    treeToggleBtn.Content = new FontIcon
                    {
                        Glyph = item.IsExpanded ? "\uE70D" : "\uE76C",
                        FontSize = 10
                    };
                    treeToggleBtn.Tag = item;
                    treeToggleBtn.Click -= TreeToggleButton_Click;
                    treeToggleBtn.Click += TreeToggleButton_Click;
                }

                if (iconContainer != null)
                {
                    iconContainer.Child = new FontIcon
                    {
                        Glyph = "\uE8B7",
                        FontSize = 20,
                        HorizontalAlignment = HorizontalAlignment.Center,
                        VerticalAlignment = VerticalAlignment.Center
                    };
                }
                if (fileTypeText != null)
                {
                    fileTypeText.Text = LocalizationHelper.GetString("FileType_Folder");
                }
            }
            else
            {
                if (treeToggleBtn != null)
                    treeToggleBtn.Visibility = Visibility.Collapsed;

                if (_fileService.IsImageFile(item.FileInfo.FilePath))
                {
                    if (iconContainer != null)
                    {
                        try
                        {
                            var thumbnail = await ImageService.GetThumbnailAsync(item.FileInfo);
                            if (thumbnail == null)
                            {
                                iconContainer.Child = new FontIcon
                                {
                                    Glyph = "\uE8B7",
                                    FontSize = 20,
                                    HorizontalAlignment = HorizontalAlignment.Center,
                                    VerticalAlignment = VerticalAlignment.Center
                                };
                            }

                            iconContainer.Child = new Image
                            {
                                Source = thumbnail,
                                Stretch = Stretch.UniformToFill,
                                Width = 32,
                                Height = 32
                            };

                        }
                        catch
                        {
                            iconContainer.Child = new FontIcon
                            {
                                Glyph = "\uEB9F",
                                FontSize = 20,
                                HorizontalAlignment = HorizontalAlignment.Center,
                                VerticalAlignment = VerticalAlignment.Center
                            };
                        }
                    }
                    if (fileTypeText != null)
                    {
                        fileTypeText.Text = Path.GetExtension(item.FileInfo.FilePath).ToUpper();
                    }
                }
                else
                {
                    if (iconContainer != null)
                    {
                        iconContainer.Child = new FontIcon
                        {
                            Glyph = "\uE8A5",
                            FontSize = 20,
                            HorizontalAlignment = HorizontalAlignment.Center,
                            VerticalAlignment = VerticalAlignment.Center
                        };
                    }
                    if (fileTypeText != null)
                    {
                        var ext = Path.GetExtension(item.FileInfo.FilePath);
                        fileTypeText.Text = string.IsNullOrEmpty(ext) ? LocalizationHelper.GetString("FileType_File") : ext.ToUpper();
                    }
                }
            }
        }

        private void TreeToggleButton_Click(object sender, RoutedEventArgs e)
        {
            if (sender is Button btn && btn.Tag is GeFileView item)
            {
                if (item.IsExpanded)
                    CollapseTreeNode(item);
                else
                    _ = ExpandTreeNodeAsync(item, btn);
            }
        }

        private async Task ExpandTreeNodeAsync(GeFileView parentItem, Button toggleButton)
        {
            // 立即切换为加载图标，防止重复点击
            toggleButton.IsEnabled = false;
            toggleButton.Content = new ProgressRing
            {
                Width = 14,
                Height = 14,
                IsActive = true
            };

            try
            {
                var children = await _fileService.LoadFilesAsync(
                    parentItem.FileInfo.FilePath, DispatcherQueue, _showHiddenFiles, _showExcludedFiles);

                // 批量插入，减少多次 CollectionChanged 触发的视觉跳动
                int insertIndex = FilesCollection.IndexOf(parentItem) + 1;
                var newItems = children
                    .Select(c => new GeFileView(c) { TreeLevel = parentItem.TreeLevel + 1 })
                    .ToList();
                foreach (var newItem in newItems)
                    FilesCollection.Insert(insertIndex++, newItem);

                parentItem.IsExpanded = true;
                toggleButton.Content = new FontIcon { Glyph = "\uE70D", FontSize = 10 };
            }
            catch (Exception ex)
            {
                StatusBarText.Text = $"错误: 无法展开文件夹 - {ex.Message}";
                toggleButton.Content = new FontIcon { Glyph = "\uE76C", FontSize = 10 };
            }
            finally
            {
                toggleButton.IsEnabled = true;
            }
        }

        private void CollapseTreeNode(GeFileView parentItem)
        {
            int parentIndex = FilesCollection.IndexOf(parentItem);
            if (parentIndex < 0) return;

            // 移除所有后代（TreeLevel > 父节点级别的连续项）
            while (parentIndex + 1 < FilesCollection.Count &&
                   FilesCollection[parentIndex + 1].TreeLevel > parentItem.TreeLevel)
            {
                FilesCollection.RemoveAt(parentIndex + 1);
            }

            parentItem.IsExpanded = false;
            UpdateTreeToggleIcon(parentItem);
        }

        private void UpdateTreeToggleIcon(GeFileView item)
        {
            if (FileListView.ContainerFromItem(item) is ListViewItem container &&
                container.ContentTemplateRoot is Grid grid &&
                grid.FindName("TreeToggleButton") is Button btn &&
                btn.Content is FontIcon icon)
            {
                icon.Glyph = item.IsExpanded ? "\uE70D" : "\uE76C";
            }
        }

        private void FileGridView_SizeChanged(object sender, SizeChangedEventArgs e)
        {
            // Calculate item width based on GridView width and column count
            // Assuming 4 columns by default, adjust as needed
            const int columnCount = 8;
            double itemWidth = (FileGridView.ActualWidth - 4) / columnCount; // 4px for margins

            if (FileGridView.ItemsPanelRoot is ItemsWrapGrid wrapGrid)
            {
                wrapGrid.ItemWidth = itemWidth;
                wrapGrid.ItemHeight = itemWidth; // Keep 1:1 aspect ratio
            }
        }

        private async void myButton_Click(object sender, RoutedEventArgs e)
        {
            //myButton.Content = "Clicked";

            //var cls = new CppWinRTComponent.Class();
            //var sum = cls.Add(2, 3);
            //Console.WriteLine($"sum: {sum}");

            await SelectAndProcessDirectoryAsync();


            //var stackPanel = new StackPanel();
            //stackPanel.Orientation = Orientation.Horizontal;
            //stackPanel.HorizontalAlignment = HorizontalAlignment.Left;
            //stackPanel.VerticalAlignment = VerticalAlignment.Top;

            //var newButton = new Button();
            //newButton.Content = "NewButton";

            //stackPanel.Children.Add(newButton);

            //FilesStack.Children.Add(stackPanel);

            //var aaa = Logger.Info("xxxxxx333");
            //Console.WriteLine($"aaa = {aaa}");

        }

        #region Sidebar Resize Logic

        private void ResizeGripper_PointerEntered(object sender, PointerRoutedEventArgs e)
        {
            if (sender is Border border)
            {
                // 使用更明显的视觉反馈
                border.Background = new SolidColorBrush(Microsoft.UI.ColorHelper.FromArgb(128, 200, 200, 200));
            }
        }

        private void ResizeGripper_PointerExited(object sender, PointerRoutedEventArgs e)
        {
            if (!_isResizing)
            {
                if (sender is Border border)
                {
                    border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                }
            }
        }

        private void ResizeGripper_PointerPressed(object sender, PointerRoutedEventArgs e)
        {
            if (sender is Border border)
            {
                _isResizing = true;
                _startX = e.GetCurrentPoint(this).Position.X;
                _startWidth = SidebarColumn.ActualWidth;
                border.CapturePointer(e.Pointer);
                // 拖动时在Page级别设置光标
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.SizeWestEast);
                e.Handled = true;
            }
        }

        private void ResizeGripper_PointerMoved(object sender, PointerRoutedEventArgs e)
        {
            if (_isResizing)
            {
                var currentX = e.GetCurrentPoint(this).Position.X;
                var delta = currentX - _startX;
                var newWidth = _startWidth + delta;

                // 限制宽度在最小和最大值之间
                newWidth = Math.Max(MinSidebarWidth, Math.Min(MaxSidebarWidth, newWidth));

                SidebarColumn.Width = new GridLength(newWidth);
                e.Handled = true;
            }
        }

        private void ResizeGripper_PointerReleased(object sender, PointerRoutedEventArgs e)
        {
            if (_isResizing && sender is Border border)
            {
                _isResizing = false;
                border.ReleasePointerCapture(e.Pointer);
                border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                // 恢复默认光标
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.Arrow);
                e.Handled = true;
            }
        }

        private void ResizeGripper_PointerCaptureLost(object sender, PointerRoutedEventArgs e)
        {
            if (_isResizing)
            {
                _isResizing = false;
                if (sender is Border border)
                {
                    border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                }
                // 恢复默认光标
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.Arrow);
            }
        }

        #endregion

        #region Column Header Resize Logic

        private void ColumnDivider_PointerEntered(object sender, PointerRoutedEventArgs e)
        {
            if (sender is Border border)
            {
                border.Background = new SolidColorBrush(Microsoft.UI.ColorHelper.FromArgb(128, 200, 200, 200));
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.SizeWestEast);
            }
        }

        private void ColumnDivider_PointerExited(object sender, PointerRoutedEventArgs e)
        {
            if (!_isColumnResizing)
            {
                if (sender is Border border)
                {
                    border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                }
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.Arrow);
            }
        }

        private void ColumnDivider_PointerPressed(object sender, PointerRoutedEventArgs e)
        {
            if (sender is Border border && border.Tag is string tagStr && int.TryParse(tagStr, out int colIndex))
            {
                _isColumnResizing = true;
                _resizingColumnIndex = colIndex;
                _columnResizeStartX = e.GetCurrentPoint(this).Position.X;
                _columnResizeStartWidth = colIndex == 0 ? _modifiedColumnWidth : _typeColumnWidth;
                border.CapturePointer(e.Pointer);
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.SizeWestEast);
                e.Handled = true;
            }
        }

        private void ColumnDivider_PointerMoved(object sender, PointerRoutedEventArgs e)
        {
            if (_isColumnResizing)
            {
                var currentX = e.GetCurrentPoint(this).Position.X;
                var delta = currentX - _columnResizeStartX;

                if (_resizingColumnIndex == 0)
                {
                    var newWidth = Math.Max(MinColumnWidth, _columnResizeStartWidth - delta);
                    _modifiedColumnWidth = newWidth;
                    HeaderModifiedColumn.Width = new GridLength(newWidth);
                }
                else if (_resizingColumnIndex == 1)
                {
                    var newWidth = Math.Max(MinColumnWidth, _columnResizeStartWidth - delta);
                    _typeColumnWidth = newWidth;
                    HeaderTypeColumn.Width = new GridLength(newWidth);
                }

                SyncAllItemColumnWidths();
                e.Handled = true;
            }
        }

        private void ColumnDivider_PointerReleased(object sender, PointerRoutedEventArgs e)
        {
            if (_isColumnResizing && sender is Border border)
            {
                _isColumnResizing = false;
                border.ReleasePointerCapture(e.Pointer);
                border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.Arrow);
                e.Handled = true;
            }
        }

        private void ColumnDivider_PointerCaptureLost(object sender, PointerRoutedEventArgs e)
        {
            if (_isColumnResizing)
            {
                _isColumnResizing = false;
                if (sender is Border border)
                {
                    border.Background = new SolidColorBrush(Microsoft.UI.Colors.Transparent);
                }
                ProtectedCursor = Microsoft.UI.Input.InputSystemCursor.Create(Microsoft.UI.Input.InputSystemCursorShape.Arrow);
            }
        }

        private void ColumnDivider_DoubleTapped(object sender, DoubleTappedRoutedEventArgs e)
        {
            if (sender is Border border && border.Tag is string tagStr && int.TryParse(tagStr, out int colIndex))
            {
                double maxWidth = MinColumnWidth;

                for (int i = 0; i < FilesCollection.Count; i++)
                {
                    if (FileListView.ContainerFromIndex(i) is ListViewItem container &&
                        container.ContentTemplateRoot is Grid itemGrid)
                    {
                        TextBlock target = null;
                        if (colIndex == 0)
                            target = itemGrid.FindName("ListFileModified") as TextBlock;
                        else if (colIndex == 1)
                            target = itemGrid.FindName("ListFileType") as TextBlock;

                        if (target != null)
                        {
                            target.Measure(new Windows.Foundation.Size(double.PositiveInfinity, double.PositiveInfinity));
                            maxWidth = Math.Max(maxWidth, target.DesiredSize.Width + 16);
                        }
                    }
                }

                if (colIndex == 0)
                {
                    _modifiedColumnWidth = maxWidth;
                    HeaderModifiedColumn.Width = new GridLength(maxWidth);
                }
                else if (colIndex == 1)
                {
                    _typeColumnWidth = maxWidth;
                    HeaderTypeColumn.Width = new GridLength(maxWidth);
                }

                SyncAllItemColumnWidths();
                e.Handled = true;
            }
        }

        private void SyncItemColumnWidths(Grid itemGrid)
        {
            if (itemGrid.ColumnDefinitions.Count >= 5)
            {
                itemGrid.ColumnDefinitions[2].Width = new GridLength(_modifiedColumnWidth);
                itemGrid.ColumnDefinitions[4].Width = new GridLength(_typeColumnWidth);
            }
        }

        private void SyncAllItemColumnWidths()
        {
            for (int i = 0; i < FilesCollection.Count; i++)
            {
                if (FileListView.ContainerFromIndex(i) is ListViewItem container &&
                    container.ContentTemplateRoot is Grid itemGrid)
                {
                    SyncItemColumnWidths(itemGrid);
                }
            }
        }

        #endregion

        #region Context Menu Logic

        private void FileContainer_RightTapped(object sender, RightTappedRoutedEventArgs e)
        {
            if (sender is Border border && border.Tag is GeFileView fileView)
            {
                _contextMenuTargetItem = fileView;
                FileContextMenu.ShowAt(border, e.GetPosition(border));
                e.Handled = true;
            }
        }

        private void FileListItem_RightTapped(object sender, RightTappedRoutedEventArgs e)
        {
            if (sender is Grid grid)
            {
                var container = FileListView.ContainerFromItem(grid.DataContext) as ListViewItem;
                if (container != null)
                {
                    var item = FileListView.ItemFromContainer(container) as GeFileView;
                    if (item != null)
                    {
                        _contextMenuTargetItem = item;
                        FileContextMenu.ShowAt(grid, e.GetPosition(grid));
                        e.Handled = true;
                    }
                }
            }
        }

        private async void DeleteMenuItem_Click(object sender, RoutedEventArgs e)
        {
            if (_contextMenuTargetItem != null)
            {
                await DeleteFileWithConfirmationAsync(_contextMenuTargetItem);
                _contextMenuTargetItem = null;
            }
        }

        private async Task DeleteFileWithConfirmationAsync(GeFileView item)
        {
            var fileName = Path.GetFileName(item.FileInfo.FilePath);

            if (!File.Exists(item.FileInfo.FilePath) && !Directory.Exists(item.FileInfo.FilePath))
            {
                var notFoundDialog = new ContentDialog
                {
                    XamlRoot = this.XamlRoot,
                    Title = LocalizationHelper.GetString("Error_Title"),
                    Content = LocalizationHelper.GetFormattedString("Error_FileNotFound", fileName),
                    CloseButtonText = LocalizationHelper.GetString("OK_Button")
                };
                await notFoundDialog.ShowAsync();
                FilesCollection.Remove(item);
                UpdateStatusBar();
                return;
            }

            var confirmDialog = new ContentDialog
            {
                XamlRoot = this.XamlRoot,
                Title = LocalizationHelper.GetString("Delete_Confirm_Title"),
                Content = LocalizationHelper.GetFormattedString("Delete_Confirm_Message", fileName),
                PrimaryButtonText = LocalizationHelper.GetString("Delete_Button"),
                CloseButtonText = LocalizationHelper.GetString("Cancel_Button")
            };

            var result = await confirmDialog.ShowAsync();
            if (result != ContentDialogResult.Primary)
                return;

            try
            {
                _fileService.MoveToRecycleBin(item.FileInfo.FilePath, item.FileInfo.IsDirectory);
                FilesCollection.Remove(item);
                StatusBarText.Text = LocalizationHelper.GetFormattedString("Status_Deleted", fileName);
            }
            catch (Exception ex)
            {
                var errorDialog = new ContentDialog
                {
                    XamlRoot = this.XamlRoot,
                    Title = LocalizationHelper.GetString("Delete_Failed_Title"),
                    Content = LocalizationHelper.GetFormattedString("Delete_Failed_Message", fileName, ex.Message),
                    CloseButtonText = LocalizationHelper.GetString("OK_Button")
                };
                await errorDialog.ShowAsync();
            }
        }

        #endregion
    }
}
