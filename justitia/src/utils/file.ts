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

export function isTextFile(filePath: string): boolean {
    const ext = getExt(filePath).toLowerCase();
    const textExts = [
        '.txt', '.md', '.markdown', '.json', '.ts', '.tsx', '.js', '.jsx', '.mjs', '.cjs',
        '.css', '.scss', '.sass', '.less', '.html', '.htm', '.xml', '.yaml', '.yml',
        '.csv', '.log', '.py', '.sh', '.bash', '.zsh', '.fish', '.env', '.toml',
        '.ini', '.cfg', '.conf', '.gitignore', '.gitattributes', '.editorconfig',
        '.eslintrc', '.prettierrc', '.babelrc', '.rs', '.go', '.java', '.kt',
        '.swift', '.c', '.cpp', '.h', '.hpp', '.cs', '.php', '.rb', '.lua',
        '.r', '.sql', '.graphql', '.gql', '.vue', '.svelte', '.lock',
    ];
    return textExts.includes(ext);
}
