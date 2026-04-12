'use client'

import React, {useEffect, useRef, useState} from 'react';
import {useNavigate, useParams, useSearchParams} from 'react-router';
import {JAPageLayout} from '@/layout/layout';
import {css} from '@/gen/styled/css';
import {
    clientGetDirectoryEntry,
    clientGetFileEntry,
    clientRequestFilePermission,
    IFileEntry,
} from '@/services/service';
import {isImageFile, isTextFile} from '@/utils/file';
import {defaultLanguage, getTargetLang} from '@/locales/language';
import ArrowBackIcon from '@mui/icons-material/ArrowBack';
import InsertDriveFileIcon from '@mui/icons-material/InsertDriveFile';
import IconButton from '@mui/material/IconButton';
import Tooltip from '@mui/material/Tooltip';
import Button from '@mui/material/Button';
import DescriptionIcon from '@mui/icons-material/Description';

type LoadState = 'idle' | 'loading' | 'loaded' | 'permission' | 'error';

function formatFileSize(bytes: number): string {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
    if (bytes < 1024 * 1024 * 1024) return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
    return `${(bytes / (1024 * 1024 * 1024)).toFixed(1)} GB`;
}

export default function JAFilePreviewPage() {
    const {lang: rawLang} = useParams();
    const lang = rawLang ? rawLang : getTargetLang(navigator.language, defaultLanguage);
    const [searchParams] = useSearchParams();
    const navigate = useNavigate();

    const fileKey = searchParams.get('fileKey') || '';

    const [fileEntry, setFileEntry] = useState<IFileEntry | null>(null);
    const [loadState, setLoadState] = useState<LoadState>('idle');
    const [errorMsg, setErrorMsg] = useState('');
    const [textContent, setTextContent] = useState('');
    const [imageUrl, setImageUrl] = useState('');
    const [fileSize, setFileSize] = useState(0);
    const [fileMimeType, setFileMimeType] = useState('');

    // Keep a ref to the current object URL for cleanup
    const imageUrlRef = useRef('');

    // Revoke object URL when component unmounts or image changes
    useEffect(() => {
        return () => {
            if (imageUrlRef.current) URL.revokeObjectURL(imageUrlRef.current);
        };
    }, []);

    useEffect(() => {
        if (!fileKey) return;
        loadFileEntry(fileKey);
    }, [fileKey]);

    async function loadFileEntry(key: string) {
        setLoadState('loading');
        try {
            const entry = await clientGetFileEntry(key);
            setFileEntry(entry);
            // Check permission via parent directory
            const parentEntry = await clientGetDirectoryEntry(entry.parentDirKey);
            const status = await parentEntry.dirHandle.queryPermission({mode: 'read'});
            if (status !== 'granted') {
                setLoadState('permission');
                return;
            }
            await loadFileContent(entry);
        } catch (err) {
            setErrorMsg((err as Error).message || String(err));
            setLoadState('error');
        }
    }

    async function loadFileContent(entry: IFileEntry) {
        try {
            const file: File = await entry.fileHandle.getFile();
            setFileSize(file.size);
            setFileMimeType(file.type);

            if (isImageFile(entry.name)) {
                // Revoke previous URL if any
                if (imageUrlRef.current) URL.revokeObjectURL(imageUrlRef.current);
                const url = URL.createObjectURL(file);
                imageUrlRef.current = url;
                setImageUrl(url);
            } else if (isTextFile(entry.name)) {
                const text = await file.text();
                setTextContent(text);
            }
            setLoadState('loaded');
        } catch (err) {
            setErrorMsg((err as Error).message || String(err));
            setLoadState('error');
        }
    }

    async function handleGrantPermission() {
        if (!fileEntry) return;
        try {
            const parentEntry = await clientGetDirectoryEntry(fileEntry.parentDirKey);
            const ok = await clientRequestFilePermission(parentEntry);
            if (ok) {
                await loadFileContent(fileEntry);
                setLoadState('loaded');
            }
        } catch (err) {
            setErrorMsg((err as Error).message || String(err));
            setLoadState('error');
        }
    }

    const handleBack = () => navigate(-1);

    const renderContent = () => {
        if (!fileKey) {
            return <div className={previewStyles.center}>
                <span className={previewStyles.hint}>无效的文件链接</span>
            </div>;
        }
        if (loadState === 'idle' || loadState === 'loading') {
            return <div className={previewStyles.center}>
                <span className={previewStyles.hint}>加载中...</span>
            </div>;
        }
        if (loadState === 'permission') {
            return <div className={previewStyles.center}>
                <Button variant="outlined" size="small" onClick={handleGrantPermission}>
                    点击授权访问文件
                </Button>
            </div>;
        }
        if (loadState === 'error') {
            return <div className={previewStyles.center}>
                <span className={previewStyles.hint}>加载失败：{errorMsg}</span>
            </div>;
        }
        if (!fileEntry || loadState !== 'loaded') return null;

        const {name} = fileEntry;

        if (isImageFile(name) && imageUrl) {
            return <div className={previewStyles.imageContainer}>
                <img className={previewStyles.image} src={imageUrl} alt={name}/>
            </div>;
        }

        if (isTextFile(name)) {
            return <pre className={previewStyles.textContent}>{textContent}</pre>;
        }

        // Other files — show icon + name
        return <div className={previewStyles.center}>
            <InsertDriveFileIcon sx={{fontSize: '5rem', color: '#90a4ae'}}/>
            <span className={previewStyles.otherFileName}>{name}</span>
        </div>;
    };

    return <JAPageLayout lang={lang}>
        <div className={previewStyles.page}>

            {/* ── Top toolbar ── */}
            <div className={previewStyles.toolbar}>
                <div className={previewStyles.toolbarLeft}>
                    <Tooltip title="返回" arrow>
                        <IconButton size="small" onClick={handleBack}
                                    sx={{color: 'var(--text-color, #333)'}}>
                            <ArrowBackIcon fontSize="small"/>
                        </IconButton>
                    </Tooltip>
                    <DescriptionIcon sx={{fontSize: '1rem', color: '#90a4ae', flexShrink: 0}}/>
                    <span className={previewStyles.toolbarTitle}>
                        {fileEntry?.name || '文件预览'}
                    </span>
                </div>
            </div>

            {/* ── Content area ── */}
            <div className={previewStyles.content}>
                {renderContent()}
            </div>

            {/* ── Bottom status bar ── */}
            <div className={previewStyles.statusBar}>
                {fileEntry
                    ? <>
                        <span className={previewStyles.statusItem}>{fileEntry.name}</span>
                        {fileSize > 0 && (
                            <span className={previewStyles.statusItem}>· {formatFileSize(fileSize)}</span>
                        )}
                        {fileMimeType && (
                            <span className={previewStyles.statusItem}>· {fileMimeType}</span>
                        )}
                    </>
                    : <span className={previewStyles.hint}>无文件</span>
                }
            </div>

        </div>
    </JAPageLayout>;
}

const previewStyles = {
    page: css`
        display: flex;
        flex-direction: column;
        height: 100%;
        width: 100%;
        overflow: hidden;
    `,
    toolbar: css`
        flex-shrink: 0;
        display: flex;
        align-items: center;
        justify-content: space-between;
        height: 3rem;
        padding: 0 0.5rem;
        border-bottom: solid 1px #e1e1e280;
        background-color: var(--background-color);
    `,
    toolbarLeft: css`
        display: flex;
        align-items: center;
        gap: 0.4rem;
        min-width: 0;
        overflow: hidden;
    `,
    toolbarTitle: css`
        font-size: 0.875rem;
        font-weight: 500;
        color: inherit;
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
    `,
    content: css`
        flex: 1;
        min-height: 0;
        overflow: auto;
        scrollbar-width: thin;
        background-color: var(--background-color);
    `,
    center: css`
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
        height: 100%;
        width: 100%;
        gap: 1rem;
    `,
    hint: css`
        color: #bbb;
        font-size: 0.875rem;
        font-style: italic;
    `,
    imageContainer: css`
        display: flex;
        align-items: center;
        justify-content: center;
        width: 100%;
        height: 100%;
        padding: 1rem;
        box-sizing: border-box;
    `,
    image: css`
        max-width: 100%;
        max-height: 100%;
        object-fit: contain;
        border-radius: 4px;
        box-shadow: 0 2px 12px rgba(0,0,0,0.12);
    `,
    textContent: css`
        margin: 0;
        padding: 1.25rem 1.5rem;
        font-size: 0.8rem;
        font-family: 'Consolas', 'Monaco', 'Menlo', monospace;
        line-height: 1.6;
        color: inherit;
        white-space: pre-wrap;
        word-break: break-all;
        tab-size: 4;
        box-sizing: border-box;
        width: 100%;
    `,
    otherFileName: css`
        font-size: 1rem;
        color: #555;
        font-weight: 500;
        text-align: center;
        word-break: break-all;
        max-width: 320px;
    `,
    statusBar: css`
        flex-shrink: 0;
        display: flex;
        align-items: center;
        gap: 0.4rem;
        height: 1.75rem;
        padding: 0 0.75rem;
        border-top: solid 1px #e0e0e080;
        background-color: var(--background-color);
        font-size: 0.72rem;
        line-height: 1.75rem;
        color: #888;
        user-select: none;
        overflow: hidden;
        white-space: nowrap;
    `,
    statusItem: css`
        flex-shrink: 0;
        overflow: hidden;
        text-overflow: ellipsis;
    `,
}



