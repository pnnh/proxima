using System;
using System.IO;
using System.Runtime.InteropServices.WindowsRuntime;
using System.Text;
using System.Threading.Tasks;
using Windows.Storage;
using Windows.Storage.Streams;

namespace CsTextEditor.Services;

public enum DocumentIoStatus
{
    Success,
    Cancelled,
    Failed
}

public sealed class DocumentIoResult
{
    public DocumentIoStatus Status { get; init; }
    public string? Content { get; init; }
    public string? FilePath { get; init; }
    public string? DisplayName { get; init; }
    public bool HasBom { get; init; }
    public string? ErrorMessage { get; init; }
    public StorageFile? StorageFile { get; init; }
}

/// <summary>
/// Load/save UTF-8 text with BOM detection and soft size guard.
/// </summary>
public sealed class DocumentIOService
{
    public const long MaxFileBytes = 20L * 1024 * 1024;

    public async Task<DocumentIoResult> LoadAsync(StorageFile file)
    {
        try
        {
            var props = await file.GetBasicPropertiesAsync();
            if ((long)props.Size > MaxFileBytes)
            {
                return new DocumentIoResult
                {
                    Status = DocumentIoStatus.Failed,
                    ErrorMessage = $"File is too large (max {MaxFileBytes / (1024 * 1024)} MB)."
                };
            }

            using var stream = await file.OpenReadAsync();
            using var input = stream.AsStreamForRead();
            using var ms = new MemoryStream();
            await input.CopyToAsync(ms);
            var bytes = ms.ToArray();

            var hasBom = bytes.Length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF;
            string content;
            try
            {
                content = hasBom
                    ? Encoding.UTF8.GetString(bytes, 3, bytes.Length - 3)
                    : Encoding.UTF8.GetString(bytes);
            }
            catch (DecoderFallbackException)
            {
                return new DocumentIoResult
                {
                    Status = DocumentIoStatus.Failed,
                    ErrorMessage = "Could not decode file as UTF-8."
                };
            }

            return new DocumentIoResult
            {
                Status = DocumentIoStatus.Success,
                Content = content,
                FilePath = file.Path,
                DisplayName = file.Name,
                HasBom = hasBom,
                StorageFile = file
            };
        }
        catch (Exception ex)
        {
            return new DocumentIoResult
            {
                Status = DocumentIoStatus.Failed,
                ErrorMessage = ex.Message
            };
        }
    }

    public async Task<DocumentIoResult> SaveAsync(StorageFile file, string content, bool writeBom = false)
    {
        try
        {
            var encoding = new UTF8Encoding(encoderShouldEmitUTF8Identifier: writeBom);
            var bytes = encoding.GetBytes(content ?? string.Empty);
            using var stream = await file.OpenAsync(FileAccessMode.ReadWrite);
            stream.Size = 0;
            using var output = stream.GetOutputStreamAt(0);
            await output.WriteAsync(bytes.AsBuffer());
            await output.FlushAsync();

            return new DocumentIoResult
            {
                Status = DocumentIoStatus.Success,
                Content = content,
                FilePath = file.Path,
                DisplayName = file.Name,
                HasBom = writeBom,
                StorageFile = file
            };
        }
        catch (Exception ex)
        {
            return new DocumentIoResult
            {
                Status = DocumentIoStatus.Failed,
                ErrorMessage = ex.Message
            };
        }
    }
}
