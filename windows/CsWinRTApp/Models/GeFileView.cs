using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Microsoft.UI.Xaml.Media.Imaging;
using System.ComponentModel;
using System.Runtime.CompilerServices;
using System.Threading.Tasks;
using Windows.Storage;
using Windows.Storage.FileProperties;
using Windows.Storage.Streams;
using CsWinRTApp.Services;


namespace CsWinRTApp.Models
{
    public class GeFileView : INotifyPropertyChanged
    {
        public StorageFile? ImageFile { get; set; }
        public BitmapImage? BitmapImage { get; set; }

        public GeFileInfo FileInfo { get; set; }

        public bool IsWebpPending
        {
            get => FileInfo.IsWebpPending;
            set
            {
                if (FileInfo.IsWebpPending != value)
                {
                    FileInfo.IsWebpPending = value;
                    OnPropertyChanged();
                }
            }
        }

        public bool IsSvgPending
        {
            get => FileInfo.IsSvgPending;
            set
            {
                if (FileInfo.IsSvgPending != value)
                {
                    FileInfo.IsSvgPending = value;
                    OnPropertyChanged();
                }
            }
        }

        public string LastModifiedDisplay =>
            FileInfo.LastModified == DateTime.MinValue ? "" : FileInfo.LastModified.ToString("yyyy/MM/dd HH:mm");

        public int TreeLevel { get; set; } = 0;
        public bool IsExpanded { get; set; } = false;

        public event PropertyChangedEventHandler? PropertyChanged;

        public GeFileView(GeFileInfo fileInfo)
        {
            FileInfo = fileInfo;
            // 订阅FileInfo的PropertyChanged事件，转发给UI
            FileInfo.PropertyChanged += (s, e) =>
            {
                // 当FileInfo的任何属性改变时，通知UI相关属性也改变了
                if (e.PropertyName == nameof(GeFileInfo.IsWebpPending))
                {
                    OnPropertyChanged(nameof(IsWebpPending));
                    // WebP转换完成，清除缓存的BitmapImage以便重新加载
                    if (!FileInfo.IsWebpPending)
                    {
                        BitmapImage = null;
                        OnPropertyChanged(nameof(BitmapImage));
                    }
                }
                else if (e.PropertyName == nameof(GeFileInfo.IsSvgPending))
                {
                    OnPropertyChanged(nameof(IsSvgPending));
                    // SVG转换完成，清除缓存的BitmapImage以便重新加载
                    if (!FileInfo.IsSvgPending)
                    {
                        BitmapImage = null;
                        OnPropertyChanged(nameof(BitmapImage));
                    }
                }
                else if (e.PropertyName == nameof(GeFileInfo.ThumbnailPath))
                {
                    OnPropertyChanged(nameof(FileInfo));
                    BitmapImage = null;
                    OnPropertyChanged(nameof(BitmapImage));
                }
            };
        }

        protected void OnPropertyChanged([CallerMemberName] string name = null) =>
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}
