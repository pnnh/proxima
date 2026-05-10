using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace CsWinRTApp.Pages
{
    public sealed partial class SettingsPage : Page
    {
        public SettingsPage()
        {
            this.InitializeComponent();

#if !DEBUG
            // Hide developer tools section in non-debug builds.
            DevToolsHeader.Visibility = Visibility.Collapsed;
            TestModelButton.Visibility = Visibility.Collapsed;
#endif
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
