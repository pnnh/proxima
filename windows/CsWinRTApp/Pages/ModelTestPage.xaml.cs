using CsWinRTApp.Helpers;
using CsWinRTApp.Services;
using Magnetic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Threading;
using System.Threading.Tasks;

namespace CsWinRTApp.Pages
{
    public sealed partial class ModelTestPage : Page
    {
        private readonly MagneticGrpcClient _grpc = MagneticGrpcClient.Shared;
        private CancellationTokenSource? _generateCts;
        private IReadOnlyList<ModelInfo>? _models;

        public ModelTestPage()
        {
            this.InitializeComponent();
            _grpc.ConnectionStateChanged += OnConnectionStateChanged;
        }

        // ── Navigation ────────────────────────────────────────────────────────

        protected override void OnNavigatedTo(NavigationEventArgs e)
        {
            base.OnNavigatedTo(e);
            ApplyConnectionState(_grpc.ConnectionState);
        }

        protected override void OnNavigatedFrom(NavigationEventArgs e)
        {
            base.OnNavigatedFrom(e);
            _grpc.ConnectionStateChanged -= OnConnectionStateChanged;
            _generateCts?.Cancel();
        }

        // ── Connection ────────────────────────────────────────────────────────

        private async void ConnectButton_Click(object sender, RoutedEventArgs e)
        {
            if (_grpc.ConnectionState == ConnectionState.Connected)
                _grpc.Disconnect();
            else
                await _grpc.ConnectAsync();
        }

        private void OnConnectionStateChanged(object? sender, ConnectionState state)
        {
            DispatcherQueue.TryEnqueue(() =>
            {
                ApplyConnectionState(state);
                if (state == ConnectionState.Connected)
                    _ = RefreshModelsAsync();
                else
                    ClearModels();
            });
        }

        private void ApplyConnectionState(ConnectionState state)
        {
            switch (state)
            {
                case ConnectionState.Disconnected:
                    ConnectingRing.Visibility = Visibility.Collapsed;
                    ConnectingRing.IsActive = false;
                    ConnectionStatusText.Text = LocalizationHelper.GetString("ModelTest_NotConnected");
                    ConnectButtonText.Text = LocalizationHelper.GetString("ModelTest_Connect");
                    ConnectButton.IsEnabled = true;
                    SendButton.IsEnabled = false;
                    RefreshModelsButton.IsEnabled = false;
                    ModelComboBox.IsEnabled = false;
                    break;

                case ConnectionState.Connecting:
                    ConnectingRing.Visibility = Visibility.Visible;
                    ConnectingRing.IsActive = true;
                    ConnectionStatusText.Text = LocalizationHelper.GetString("ModelTest_Connecting");
                    ConnectButton.IsEnabled = false;
                    SendButton.IsEnabled = false;
                    break;

                case ConnectionState.Connected:
                    ConnectingRing.Visibility = Visibility.Collapsed;
                    ConnectingRing.IsActive = false;
                    ConnectionStatusText.Text = LocalizationHelper.GetString("ModelTest_Connected");
                    ConnectButtonText.Text = LocalizationHelper.GetString("ModelTest_Disconnect");
                    ConnectButton.IsEnabled = true;
                    RefreshModelsButton.IsEnabled = true;
                    ModelComboBox.IsEnabled = true;
                    UpdateSendButtonState();
                    break;

                case ConnectionState.Error:
                    ConnectingRing.Visibility = Visibility.Collapsed;
                    ConnectingRing.IsActive = false;
                    ConnectionStatusText.Text = $"{LocalizationHelper.GetString("Error_Title")}: {_grpc.LastError}";
                    ConnectButtonText.Text = LocalizationHelper.GetString("ModelTest_Retry");
                    ConnectButton.IsEnabled = true;
                    SendButton.IsEnabled = false;
                    RefreshModelsButton.IsEnabled = false;
                    ModelComboBox.IsEnabled = false;
                    break;
            }
        }

        // ── Models ────────────────────────────────────────────────────────────

        private async void RefreshModelsButton_Click(object sender, RoutedEventArgs e)
        {
            await RefreshModelsAsync();
        }

        private async Task RefreshModelsAsync()
        {
            RefreshRing.Visibility = Visibility.Visible;
            RefreshRing.IsActive = true;
            RefreshModelsButton.IsEnabled = false;

            try
            {
                _models = await _grpc.ListModelsAsync();
                PopulateModelPicker(_models);
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[ModelTestPage] ListModels failed: {ex.Message}");
            }
            finally
            {
                RefreshRing.IsActive = false;
                RefreshRing.Visibility = Visibility.Collapsed;
                RefreshModelsButton.IsEnabled = _grpc.ConnectionState == ConnectionState.Connected;
            }
        }

        private void PopulateModelPicker(IReadOnlyList<ModelInfo> models)
        {
            ModelComboBox.Items.Clear();

            if (models.Count == 0)
            {
                NoModelsText.Text = LocalizationHelper.GetString("ModelTest_NoModelsFound");
                NoModelsText.Visibility = Visibility.Visible;
                UpdateSendButtonState();
                return;
            }

            NoModelsText.Visibility = Visibility.Collapsed;

            // "默认" = empty model name, uses whatever the server already has loaded.
            ModelComboBox.Items.Add(new ComboBoxItem { Content = LocalizationHelper.GetString("ModelTest_Default"), Tag = "" });

            foreach (var m in models)
            {
                ModelComboBox.Items.Add(new ComboBoxItem
                {
                    Content = string.IsNullOrEmpty(m.Name) ? m.Path : m.Name,
                    Tag = m.Path,
                });
            }

            ModelComboBox.SelectedIndex = 0;
            UpdateSendButtonState();
        }

        private void ClearModels()
        {
            ModelComboBox.Items.Clear();
            _models = null;
            NoModelsText.Text = LocalizationHelper.GetString("ModelTest_AutoLoadHintText");
            NoModelsText.Visibility = Visibility.Visible;
        }

        // ── Generate (streaming) ──────────────────────────────────────────────

        private async void SendButton_Click(object sender, RoutedEventArgs e)
        {
            var prompt = PromptTextBox.Text?.Trim();
            if (string.IsNullOrEmpty(prompt)) return;

            var modelPath = (ModelComboBox.SelectedItem as ComboBoxItem)?.Tag as string ?? "";

            _generateCts = new CancellationTokenSource();
            SetGeneratingState(true);
            ResultTextBlock.Text = string.Empty;

            try
            {
                await foreach (var token in _grpc.GenerateAsync(
                    prompt,
                    modelName: modelPath,
                    cancellationToken: _generateCts.Token))
                {
                    ResultTextBlock.Text += token;
                    ResultScrollViewer.ChangeView(null, ResultScrollViewer.ScrollableHeight, null);
                }
            }
            catch (OperationCanceledException)
            {
                // Normal: user pressed Stop.
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[ModelTestPage] GenerateAsync failed: {ex.Message}");
                var dialog = new ContentDialog
                {
                    Title = LocalizationHelper.GetString("ModelTest_InferenceFailed"),
                    Content = ex.Message,
                    CloseButtonText = LocalizationHelper.GetString("OK_Button"),
                    XamlRoot = this.XamlRoot,
                };
                _ = dialog.ShowAsync();
            }
            finally
            {
                _generateCts?.Dispose();
                _generateCts = null;
                SetGeneratingState(false);
            }
        }

        private void StopButton_Click(object sender, RoutedEventArgs e)
        {
            _generateCts?.Cancel();
        }

        private void SetGeneratingState(bool generating)
        {
            GeneratingRing.IsActive = generating;
            GeneratingRing.Visibility = generating ? Visibility.Visible : Visibility.Collapsed;
            SendIcon.Visibility = generating ? Visibility.Collapsed : Visibility.Visible;
            SendButtonText.Text = generating ? LocalizationHelper.GetString("ModelTest_Generating") : LocalizationHelper.GetString("ModelTest_Send");
            SendButton.IsEnabled = !generating && _grpc.ConnectionState == ConnectionState.Connected;
            StopButton.Visibility = generating ? Visibility.Visible : Visibility.Collapsed;
            ModelComboBox.IsEnabled = !generating;
            RefreshModelsButton.IsEnabled = !generating && _grpc.ConnectionState == ConnectionState.Connected;
        }

        private void UpdateSendButtonState()
        {
            SendButton.IsEnabled = _grpc.ConnectionState == ConnectionState.Connected
                && _generateCts is null;
        }

        // ── Back ──────────────────────────────────────────────────────────────

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if (this.Frame.CanGoBack)
                this.Frame.GoBack();
        }
    }
}
