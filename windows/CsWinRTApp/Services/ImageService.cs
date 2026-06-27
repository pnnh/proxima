using Microsoft.UI.Xaml.Media.Imaging;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Threading;
using System.Threading.Tasks;
using Windows.Graphics.Imaging;
using Windows.Storage;
using Windows.Storage.FileProperties;
using Windows.Storage.Streams;
using CsWinRTApp.Models;

namespace CsWinRTApp.Services
{
    /// <summary>
    /// WebP 图像处理服务
    /// 需要安装 NuGet 包: SkiaSharp, SkiaSharp.NativeAssets.Win32
    /// </summary>
    public class ImageService
    {
        // 用于诊断并发问题
        private static int _activeDecodes = 0;

        // 跟踪总解码次数，用于内存管理
        private static int _totalDecodes = 0;

        private static readonly string _convertedPngDir =
            Path.Combine(Path.GetTempPath(), "CsWinRTApp", "ConvertedToPng");




        public static async Task<BitmapImage?> GetThumbnailAsync(GeFileInfo fileInfo)
        {
            if (string.IsNullOrEmpty(fileInfo.FilePath))
            {
                throw new Exception("File path is null or empty.");
            }
            string pngName = FileService.GetUniquePngFileName(fileInfo.FilePath);
            string tempPngDir = Path.Combine(Path.GetTempPath(), "CsWinRTApp", "ConvertedToPng");
            string pngPath = Path.Combine(tempPngDir, pngName);
            var thumbnailFile = fileInfo.FilePath;
            // 检验文件是否存在
            if (File.Exists(pngPath))
            {
                thumbnailFile = pngPath;
            }

            try
            {
                var bitmap = new BitmapImage();

                var imageFile = await StorageFile.GetFileFromPathAsync(thumbnailFile);

                var thumbnail = await imageFile.GetThumbnailAsync(ThumbnailMode.PicturesView, 200);
                if (thumbnail == null)
                {
                    return null;
                }
                bitmap.SetSource(thumbnail);

                return bitmap;
            }
            catch (Exception ex)
            {
                System.Diagnostics.Debug.WriteLine($"[WebPImageService] Failed to get thumbnail: {ex.Message}");
                return null;
            }
        }
    }
}
