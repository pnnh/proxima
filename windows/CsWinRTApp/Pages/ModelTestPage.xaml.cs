using CsWinRTApp.Services;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Diagnostics;

namespace CsWinRTApp.Pages
{
    public sealed partial class ModelTestPage : Page
    {
        public ModelTestPage()
        {
            this.InitializeComponent();
        }

        protected override void OnNavigatedTo(NavigationEventArgs e)
        {
            base.OnNavigatedTo(e);
            LoadModels();
        }

        private void LoadModels()
        {
            var models = ModelDiscoveryService.GetAvailableModels();
            ModelComboBox.Items.Clear();

            if (models.Count == 0)
            {
                NoModelsBar.IsOpen = true;
                SendButton.IsEnabled = false;
                ModelComboBox.IsEnabled = false;
                return;
            }

            NoModelsBar.IsOpen = false;
            ModelComboBox.IsEnabled = true;
            SendButton.IsEnabled = true;

            foreach (var name in models)
            {
                ModelComboBox.Items.Add(name);
            }

            ModelComboBox.SelectedIndex = 0;
        }

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if (this.Frame.CanGoBack)
            {
                this.Frame.GoBack();
            }
        }

        private async void SendButton_Click(object sender, RoutedEventArgs e)
        {
            var prompt = PromptTextBox.Text?.Trim();
            if (string.IsNullOrEmpty(prompt))
                return;

            var selectedModel = ModelComboBox.SelectedItem as string;
            if (string.IsNullOrEmpty(selectedModel))
                return;

            // Update UI to busy state.
            SendButton.IsEnabled = false;
            ModelComboBox.IsEnabled = false;
            InferenceRing.Visibility = Visibility.Visible;
            InferenceRing.IsActive = true;
            ResultTextBlock.Text = string.Empty;

            try
            {
                // The worker loads the model by filename; if a different model is
                // selected the worker will re-load it on the next generate call.
                var result = await WorkerService.Instance.GenerateAsync(prompt);
                ResultTextBlock.Text = result;
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[ModelTestPage] GenerateAsync failed: {ex.Message}");

                var dialog = new ContentDialog
                {
                    Title = "推理失败",
                    Content = ex.Message,
                    CloseButtonText = "确定",
                    XamlRoot = this.XamlRoot
                };
                _ = dialog.ShowAsync();
            }
            finally
            {
                InferenceRing.IsActive = false;
                InferenceRing.Visibility = Visibility.Collapsed;
                SendButton.IsEnabled = true;
                ModelComboBox.IsEnabled = true;
            }
        }
    }
}
