using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace CsWinRTApp.Services
{
    /// <summary>
    /// Scans the same candidate directories used by ModelLoader (C++) and returns
    /// the names of all discovered GGUF model files.
    /// Probe order:
    ///   1. ./models                         (development working directory)
    ///   2. %LOCALAPPDATA%\CsWinRTApp\models (installed / production)
    ///   3. ~/.cache/models                  (shared user cache)
    /// </summary>
    public static class ModelDiscoveryService
    {
        private static IEnumerable<string> CandidateDirectories()
        {
            // 1. Development: ./models relative to current working directory.
            yield return Path.Combine(Directory.GetCurrentDirectory(), "models");

            // 2. Production: %LOCALAPPDATA%\CsWinRTApp\models
            var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            if (!string.IsNullOrEmpty(localAppData))
                yield return Path.Combine(localAppData, "CsWinRTApp", "models");

            // 3. User cache: ~/.cache/models
            var userProfile = Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            if (!string.IsNullOrEmpty(userProfile))
                yield return Path.Combine(userProfile, ".cache", "models");
        }

        /// <summary>
        /// Returns distinct GGUF filenames (not full paths) found across all candidate
        /// directories, sorted alphabetically. Files found in earlier directories take
        /// precedence for de-duplication purposes.
        /// </summary>
        public static IReadOnlyList<string> GetAvailableModels()
        {
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            var result = new List<string>();

            foreach (var dir in CandidateDirectories())
            {
                if (!Directory.Exists(dir))
                    continue;

                try
                {
                    foreach (var file in Directory.EnumerateFiles(dir, "*.gguf"))
                    {
                        var name = Path.GetFileName(file);
                        if (seen.Add(name))
                            result.Add(name);
                    }
                }
                catch (UnauthorizedAccessException)
                {
                    // Skip inaccessible directories silently.
                }
            }

            result.Sort(StringComparer.OrdinalIgnoreCase);
            return result;
        }
    }
}
