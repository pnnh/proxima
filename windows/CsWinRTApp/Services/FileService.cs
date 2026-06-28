using Microsoft.UI.Dispatching;
using Microsoft.UI.Xaml;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Threading.Tasks;
using Windows.ApplicationModel;
using Windows.Storage;
using Windows.Storage.Pickers;
using CsWinRTApp.Models;
using Microsoft.VisualBasic.FileIO;


namespace CsWinRTApp.Services
{
    public sealed partial class FileService : Window
    {
        public FileService()
        {

        }

        // 生成基于文件路径的唯一PNG文件名
        public static string GetUniquePngFileName(string originalWebpPath)
        {
            // 使用SHA256哈希确保文件名唯一
            using var sha256 = SHA256.Create();
            var hashBytes = sha256.ComputeHash(Encoding.UTF8.GetBytes(originalWebpPath));
            var hashString = BitConverter.ToString(hashBytes).Replace("-", "").Substring(0, 16);

            // 保留原始文件名前缀以便识别
            var originalName = Path.GetFileNameWithoutExtension(originalWebpPath);
            if (originalName.Length > 20)
                originalName = originalName.Substring(0, 20);

            return $"{originalName}_{hashString}.png";
        }

        public bool IsImageFile(string filePath)
        {
            string[] imageExtensions = { ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".webp", ".awebp", ".svg" };
            string extension = Path.GetExtension(filePath);
            return imageExtensions.Contains(extension, StringComparer.OrdinalIgnoreCase);
        }

        public bool IsSvgFile(string filePath)
        {
            return filePath != null && Path.GetExtension(filePath).Equals(".svg", StringComparison.OrdinalIgnoreCase);
        }

        public bool IsHtmlFile(string filePath)
        {
            string[] htmlExtensions = { ".html", ".htm" };
            string extension = Path.GetExtension(filePath);
            return htmlExtensions.Contains(extension, StringComparer.OrdinalIgnoreCase);
        }

        /// <summary>
        /// 检查文件是否为 WebP 格式（包括动画 WebP）
        /// </summary>
        public static bool IsWebPFile(string filePath)
        {
            if (string.IsNullOrEmpty(filePath))
                return false;

            var extension = Path.GetExtension(filePath).ToLowerInvariant();
            return extension == ".webp" || extension == ".awebp";
        }

        public bool IsHiddenFile(string filePath)
        {
            try
            {
                var fileName = Path.GetFileName(filePath);

                // 检查是否以点或下划线开头
                if (!string.IsNullOrEmpty(fileName) && 
                    (fileName.StartsWith(".") || fileName.StartsWith("_")))
                {
                    return true;
                }

                // 检查 Windows 文件隐藏属性
                var fileInfo = new FileInfo(filePath);
                if (fileInfo.Exists && (fileInfo.Attributes & System.IO.FileAttributes.Hidden) == System.IO.FileAttributes.Hidden)
                {
                    return true;
                }

                // 检查目录的隐藏属性
                var dirInfo = new DirectoryInfo(filePath);
                if (dirInfo.Exists && (dirInfo.Attributes & System.IO.FileAttributes.Hidden) == System.IO.FileAttributes.Hidden)
                {
                    return true;
                }
            }
            catch
            {
                // 如果出错，默认不是隐藏文件
                return false;
            }

            return false;
        }

        public bool IsExcludedFile(string filePath)
        {
            try
            {
                var fileName = Path.GetFileName(filePath);

                if (string.IsNullOrEmpty(fileName))
                {
                    return false;
                }

                // 定义排除的文件/文件夹名称列表
                string[] excludedNames = 
                {
                    "node_modules",
                    "_build",
                    "obj",
                    "bin",
                    ".vs",
                    ".git",
                    ".vscode",
                    "dist",
                    "build",
                    "out",
                    "target",
                    ".idea",
                    "packages",
                    ".nuget",
                    "Debug",
                    "Release",
                    "x64",
                    "x86",
                    "ARM64",
                    ".angular",
                    ".next",
                    "coverage",
                    ".pytest_cache",
                    "__pycache__",
                    "vendor"
                };

                // 不区分大小写比较
                return excludedNames.Any(excluded => 
                    fileName.Equals(excluded, StringComparison.OrdinalIgnoreCase));
            }
            catch
            {
                return false;
            }
        }


        public async Task<List<GeFileInfo>> LoadFilesAsync(string imageDir, DispatcherQueue dispatcherQueue, bool showHiddenFiles = false, bool showExcludedFiles = true)
        {
            var list = new List<GeFileInfo>();
            string tempPngDir = Path.Combine(Path.GetTempPath(), "CsWinRTApp", "ConvertedToPng");
            Directory.CreateDirectory(tempPngDir);
            var convertTasks = new List<(GeFileInfo, string, string)>();
            var svgConvertTasks = new List<(GeFileInfo, string, string)>();

            try
            {
                // Get all directories first
                string[] directories = Directory.GetDirectories(imageDir);
                foreach (string directory in directories)
                {
                    if (!showHiddenFiles && IsHiddenFile(directory))
                        continue;
                    if (!showExcludedFiles && IsExcludedFile(directory))
                        continue;
                    var dirInfo = new DirectoryInfo(directory);
                    list.Add(new GeFileInfo(directory, true) { LastModified = dirInfo.LastWriteTime });
                }

                // Then get all files in the directory
                string[] files = Directory.GetFiles(imageDir);
                foreach (string file in files)
                {
                    if (!showHiddenFiles && IsHiddenFile(file))
                        continue;
                    if (!showExcludedFiles && IsExcludedFile(file))
                        continue;

                    string ext = Path.GetExtension(file).ToLowerInvariant();
                    if (IsWebPFile(file))
                    {
                        // 使用哈希生成唯一的PNG文件名，避免同名冲突
                        string pngName = GetUniquePngFileName(file);
                        string pngPath = Path.Combine(tempPngDir, pngName);
                        if (!File.Exists(pngPath))
                        {
                            var info = new GeFileInfo(file, false, isWebpPending: true) { LastModified = new FileInfo(file).LastWriteTime };
                            list.Add(info);
                            convertTasks.Add((info, file, pngPath));
                        }
                        else
                        {
                            list.Add(new GeFileInfo(pngPath, false) { LastModified = new FileInfo(file).LastWriteTime });
                        }
                    }
                    else if (IsSvgFile(file))
                    {
                        string svgPngName = GetUniquePngFileName(file);
                        string svgPngPath = Path.Combine(tempPngDir, svgPngName);
                        if (!File.Exists(svgPngPath))
                        {
                            var info = new GeFileInfo(file, false, isSvgPending: true) { LastModified = new FileInfo(file).LastWriteTime };
                            list.Add(info);
                            svgConvertTasks.Add((info, file, svgPngPath));
                        }
                        else
                        {
                            list.Add(new GeFileInfo(svgPngPath, false) { LastModified = new FileInfo(file).LastWriteTime });
                        }
                    }
                    else
                    {
                        list.Add(new GeFileInfo(file, false) { LastModified = new FileInfo(file).LastWriteTime });
                    }
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error loading files: {ex.Message}");
            }

            // 异步后台批量转换webp - 每张图片转换完成后立即更新UI
            if (convertTasks.Count > 0 && dispatcherQueue != null)
            {
                _ = Task.Run(async () =>
                {
                    int total = convertTasks.Count;
                    int completed = 0;

                    foreach (var (info, sourceFile, png) in convertTasks)
                    {
                        try
                        {
                            bool converted = await VulcanGrpcClient.Shared.ConvertWebPAsync(sourceFile, png);

                            completed++;

                            bool dispatched = dispatcherQueue.TryEnqueue(() =>
                            {
                                if (converted)
                                {
                                    info.ThumbnailPath = png;
                                    System.Diagnostics.Debug.WriteLine($"[FileService] WebP converted ({completed}/{total}): {Path.GetFileName(sourceFile)} => {Path.GetFileName(png)}");
                                }
                                else
                                {
                                    System.Diagnostics.Debug.WriteLine($"[FileService] WebP decode failed ({completed}/{total}): {Path.GetFileName(sourceFile)}");
                                }
                            });

                            if (!dispatched)
                            {
                                System.Diagnostics.Debug.WriteLine($"[FileService] Failed to dispatch UI update for: {Path.GetFileName(sourceFile)}");
                            }

                            // 短暂延迟以确保UI有时间刷新
                            await Task.Delay(10);
                        }
                        catch (Exception ex)
                        {
                            System.Diagnostics.Debug.WriteLine($"[FileService] Failed to convert WebP: {sourceFile} => {ex.Message}");
                            LogService.Error($"WebP conversion failed: {sourceFile}", ex);
                        }
                    }

                    System.Diagnostics.Debug.WriteLine($"[FileService] All WebP conversions completed: {completed}/{total}");
                });
            }

            // 异步后台批量渲染SVG为PNG - 通过vulcan gRPC服务处理
            if (svgConvertTasks.Count > 0 && dispatcherQueue != null)
            {
                _ = Task.Run(async () =>
                {
                    int total = svgConvertTasks.Count;
                    int completed = 0;

                    foreach (var (info, sourceFile, png) in svgConvertTasks)
                    {
                        try
                        {
                            bool converted = await VulcanGrpcClient.Shared.ConvertSvgAsync(sourceFile, png);

                            completed++;

                            bool dispatched = dispatcherQueue.TryEnqueue(() =>
                            {
                                if (converted)
                                {
                                    info.ThumbnailPath = png;
                                }
                                info.IsSvgPending = false;
                                System.Diagnostics.Debug.WriteLine($"[FileService] SVG rendered ({completed}/{total}): {Path.GetFileName(sourceFile)}");
                            });

                            if (!dispatched)
                            {
                                System.Diagnostics.Debug.WriteLine($"[FileService] Failed to dispatch SVG update for: {Path.GetFileName(sourceFile)}");
                            }

                            await Task.Delay(10);
                        }
                        catch (Exception ex)
                        {
                            System.Diagnostics.Debug.WriteLine($"[FileService] Failed to render SVG: {sourceFile} => {ex.Message}");
                            LogService.Error($"SVG rendering failed: {sourceFile}", ex);
                            dispatcherQueue.TryEnqueue(() => { info.IsSvgPending = false; });
                        }
                    }

                    System.Diagnostics.Debug.WriteLine($"[FileService] All SVG rendering completed: {completed}/{total}");
                });
            }

            return list;
        }

        public void MoveToRecycleBin(string path, bool isDirectory)
        {
            if (isDirectory)
            {
                if (!Directory.Exists(path))
                    throw new FileNotFoundException($"目录不存在: {Path.GetFileName(path)}");
                FileSystem.DeleteDirectory(path, UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin);
            }
            else
            {
                if (!File.Exists(path))
                    throw new FileNotFoundException($"文件不存在: {Path.GetFileName(path)}");
                FileSystem.DeleteFile(path, UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin);
            }
        }

    }
}