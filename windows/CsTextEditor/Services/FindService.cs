using System;

namespace CsTextEditor.Services;

public readonly record struct FindMatch(int Start, int Length);

public sealed class FindService
{
    /// <summary>
    /// Case-insensitive find next. Wraps once from start if needed; returns null if no match.
    /// </summary>
    public FindMatch? FindNext(string text, string query, int fromIndex, bool wrap = true)
    {
        if (string.IsNullOrEmpty(query) || text is null)
        {
            return null;
        }

        text ??= string.Empty;
        fromIndex = Math.Clamp(fromIndex, 0, text.Length);

        var idx = text.IndexOf(query, fromIndex, StringComparison.OrdinalIgnoreCase);
        if (idx >= 0)
        {
            return new FindMatch(idx, query.Length);
        }

        if (!wrap || fromIndex == 0)
        {
            return null;
        }

        idx = text.IndexOf(query, 0, StringComparison.OrdinalIgnoreCase);
        return idx >= 0 ? new FindMatch(idx, query.Length) : null;
    }

    public FindMatch? FindPrevious(string text, string query, int fromIndex, bool wrap = true)
    {
        if (string.IsNullOrEmpty(query) || text is null)
        {
            return null;
        }

        text ??= string.Empty;
        fromIndex = Math.Clamp(fromIndex, 0, text.Length);

        // Search in [0, fromIndex)
        var head = text.AsSpan(0, fromIndex);
        var idx = LastIndexOf(head, query);
        if (idx >= 0)
        {
            return new FindMatch(idx, query.Length);
        }

        if (!wrap)
        {
            return null;
        }

        idx = LastIndexOf(text.AsSpan(), query);
        // Avoid re-selecting the same match at fromIndex if it starts there
        if (idx >= 0 && idx != fromIndex)
        {
            return new FindMatch(idx, query.Length);
        }

        return idx >= 0 ? new FindMatch(idx, query.Length) : null;
    }

    private static int LastIndexOf(ReadOnlySpan<char> haystack, string needle)
    {
        if (needle.Length == 0 || haystack.Length < needle.Length)
        {
            return -1;
        }

        // Simple case-insensitive reverse scan
        for (var i = haystack.Length - needle.Length; i >= 0; i--)
        {
            if (haystack.Slice(i, needle.Length).Equals(needle, StringComparison.OrdinalIgnoreCase))
            {
                return i;
            }
        }

        return -1;
    }
}
