using System;
using CsWinRTApp.Helpers;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using Microsoft.Windows.AppLifecycle;
using Windows.Storage;

namespace CsWinRTApp.Pages
{
    public sealed partial class SettingsPage : Page
    {
        private bool _isInitializing = true;

        public SettingsPage()
        {
            this.InitializeComponent();

#if !DEBUG
            DevToolsHeader.Visibility = Visibility.Collapsed;
            TestModelButton.Visibility = Visibility.Collapsed;
#endif

            LoadLanguageSetting();
            _isInitializing = false;
        }

        private void LoadLanguageSetting()
        {
            var settings = ApplicationData.Current.LocalSettings;
            var savedLang = settings.Values["AppLanguage"] as string ?? "en-US";

            foreach (ComboBoxItem item in LanguageComboBox.Items)
            {
                if (item.Tag as string == savedLang)
                {
                    LanguageComboBox.SelectedItem = item;
                    return;
                }
            }

            LanguageComboBox.SelectedIndex = 0;
        }

        private async void LanguageComboBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (_isInitializing) return;

            if (LanguageComboBox.SelectedItem is ComboBoxItem selected && selected.Tag is string langTag)
            {
                var settings = ApplicationData.Current.LocalSettings;
                var currentLang = settings.Values["AppLanguage"] as string ?? "en-US";
                if (langTag == currentLang) return;

                settings.Values["AppLanguage"] = langTag;

                var dialog = new ContentDialog
                {
                    XamlRoot = this.XamlRoot,
                    Title = LocalizationHelper.GetString("Language_RestartTitle"),
                    Content = LocalizationHelper.GetString("Language_RestartRequired"),
                    PrimaryButtonText = LocalizationHelper.GetString("Language_RestartNow"),
                    CloseButtonText = LocalizationHelper.GetString("Language_RestartLater")
                };

                var result = await dialog.ShowAsync();
                if (result == ContentDialogResult.Primary)
                {
                    AppInstance.Restart("");
                }
            }
        }

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if (this.Frame.CanGoBack)
            {
                this.Frame.GoBack();
            }
        }

        private void TestModelButton_Click(object sender, RoutedEventArgs e)
        {
            this.Frame.Navigate(typeof(ModelTestPage));
        }
    }
}
