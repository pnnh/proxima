function getExt(filePath: string): string {
    // 先取最后一段（兼容含有路径的情况）
    const base = filePath.split(/[\\/]/).pop() || '';

    const lastDotIndex = base.lastIndexOf('.');

    // 没有点 / 点在最前面 / 点在最后面 → 没有扩展名
    if (lastDotIndex <= 0 || lastDotIndex === base.length - 1) {
        return '';
    }

    return base.slice(lastDotIndex).toLowerCase();   // 包含点 .xxx
}

export function getFileExt(filePath: string): string {
    return getExt(filePath);
}

export function isImageFile(filePath: string): boolean {
    const ext = getExt(filePath).toLowerCase();
    return ext === '.png' || ext === '.jpg' || ext === '.jpeg' || ext === '.gif' || ext === '.svg'
        || ext === '.webp' || ext === '.bmp' || ext === '.tiff' || ext === '.ico';
}

