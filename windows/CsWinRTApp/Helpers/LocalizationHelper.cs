using Microsoft.Windows.ApplicationModel.Resources;

namespace CsWinRTApp.Helpers
{
    public static class LocalizationHelper
    {
        private static readonly ResourceLoader _loader = new();

        public static string GetString(string key)
        {
            var value = _loader.GetString(key);
            return string.IsNullOrEmpty(value) ? key : value;
        }

        public static string GetFormattedString(string key, params object[] args)
        {
            return string.Format(GetString(key), args);
        }
    }
}
