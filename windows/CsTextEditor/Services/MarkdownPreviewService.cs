using Markdig;

namespace CsTextEditor.Services;

public sealed class MarkdownPreviewService
{
    private readonly MarkdownPipeline _pipeline = new MarkdownPipelineBuilder()
        .UseAdvancedExtensions()
        .DisableHtml() // reduce raw HTML risk in preview
        .Build();

    public string ToHtmlDocument(string markdown)
    {
        var body = Markdown.ToHtml(markdown ?? string.Empty, _pipeline);
        // Script tags should not appear from DisableHtml + Markdig defaults; strip as defense-in-depth
        body = System.Text.RegularExpressions.Regex.Replace(
            body,
            "<script[\\s\\S]*?</script>",
            string.Empty,
            System.Text.RegularExpressions.RegexOptions.IgnoreCase);

        return $$"""
            <!DOCTYPE html>
            <html>
            <head>
            <meta charset="utf-8" />
            <meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; img-src data: https: http:;" />
            <style>
              body { font-family: 'Segoe UI', sans-serif; padding: 16px; line-height: 1.5; color: #1a1a1a; background: #fafafa; }
              pre, code { font-family: Consolas, monospace; background: #f0f0f0; }
              pre { padding: 12px; overflow: auto; }
              code { padding: 1px 4px; }
              a { color: #0067c0; }
            </style>
            </head>
            <body>
            {{body}}
            </body>
            </html>
            """;
    }
}
