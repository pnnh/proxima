'use client'

import React, {useEffect, useState} from "react";
import FolderIcon from "@mui/icons-material/Folder";
import InsertDriveFileIcon from "@mui/icons-material/InsertDriveFile";
import {IDirectoryEntry, IFSEntry} from "@/services/service";
import {isImageFile} from "@/utils/file";
import {css} from "@/gen/styled/css";
import Button from "@mui/material/Button";
import {NoData} from "@/components/empty";

export function DirectoryGrid({fsEntries, currentDirEntry, permissionState, loading, onEnterDir, onGrantPermission, onOpenFile}: {
    fsEntries: IFSEntry[] | undefined,
    currentDirEntry: IDirectoryEntry | null,
    permissionState: 'idle' | 'checking' | 'granted' | 'denied',
    loading: boolean,
    onEnterDir: (subdir: IFSEntry) => void,
    onGrantPermission: () => void,
    onOpenFile?: (entry: IFSEntry) => void,
}) {
    if (permissionState === 'idle' || !currentDirEntry) {
        return <div className={gridStyles.center}>
            <span className={gridStyles.hint}>请点击「打开目录」选择一个本地目录</span>
        </div>;
    }

    if (permissionState === 'denied') {
        return <div className={gridStyles.center}>
            <Button size={'small'} variant={'outlined'} onClick={onGrantPermission}>
                点击授权访问「{currentDirEntry.name}」
            </Button>
        </div>;
    }

    if (loading || !fsEntries) {
        return <div className={gridStyles.center}>
            <span className={gridStyles.hint}>加载中...</span>
        </div>;
    }

    if (fsEntries.length === 0) {
        return <NoData size={'large'} message={'目录为空'}/>;
    }

    return <div className={gridStyles.grid}>
        {fsEntries.map((entry, index) => (
            <FSEntryCard key={index} entry={entry} onEnterDir={onEnterDir} onOpenFile={onOpenFile}/>
        ))}
    </div>;
}

function FSEntryCard({entry, onEnterDir, onOpenFile}: {
    entry: IFSEntry,
    onEnterDir: (entry: IFSEntry) => void,
    onOpenFile?: (entry: IFSEntry) => void,
}) {
    const [previewUrl, setPreviewUrl] = useState('');

    useEffect(() => {
        if (entry.kind !== 'file' || !isImageFile(entry.name)) return;
        let isMounted = true;
        let objectUrl = '';
        entry.handle.getFile().then((file: Blob) => {
            if (!isMounted) return;
            objectUrl = URL.createObjectURL(file);
            setPreviewUrl(objectUrl);
        }).catch((err: unknown) => {
            console.error('加载图片预览失败', err);
        });
        return () => {
            isMounted = false;
            if (objectUrl) URL.revokeObjectURL(objectUrl);
        };
    }, [entry]);

    const isDir = entry.kind === 'directory';

    return <div
        className={gridStyles.card}
        onDoubleClick={() => {
            if (isDir) onEnterDir(entry);
            else if (onOpenFile) onOpenFile(entry);
        }}
        style={{cursor: isDir || onOpenFile ? 'pointer' : 'default'}}
    >
        {isDir
            ? <FolderIcon sx={{fontSize: '3rem', color: '#f0c040'}}/>
            : previewUrl
                ? <img className={gridStyles.preview} src={previewUrl} alt={entry.name}/>
                : <InsertDriveFileIcon sx={{fontSize: '3rem', color: '#90a4ae'}}/>
        }
        <span className={gridStyles.name}>{entry.name}</span>
    </div>;
}

const gridStyles = {
    center: css`
        display: flex;
        align-items: center;
        justify-content: center;
        padding: 3rem;
        width: 100%;
    `,
    hint: css`
        color: #bbb;
        font-size: 0.875rem;
    `,
    grid: css`
        display: grid;
        grid-template-columns: repeat(auto-fill, minmax(120px, 1fr));
        gap: 12px;
        padding: 0.75rem;
        width: 100%;
        box-sizing: border-box;
    `,
    card: css`
        border: solid 1px #e0e0e0;
        border-radius: 8px;
        padding: 0.75rem 0.5rem;
        background-color: var(--background-color);
        box-shadow: 0 1px 3px rgba(0,0,0,0.08);
        display: flex;
        flex-direction: column;
        align-items: center;
        gap: 0.4rem;
        user-select: none;

        &:hover {
            background-color: #f5f5f5;
            box-shadow: 0 3px 6px rgba(0,0,0,0.12);
        }
    `,
    name: css`
        font-size: 0.7rem;
        text-align: center;
        word-break: break-all;
        max-width: 100%;
        overflow: hidden;
        display: -webkit-box;
        -webkit-line-clamp: 2;
        -webkit-box-orient: vertical;
    `,
    preview: css`
        height: 4rem;
        width: 4rem;
        object-fit: cover;
        border-radius: 4px;
    `,
}

// ── Left sidebar: list of saved root directories ──────────────────────────

export function DirectoryList({savedDirs, activeKey, onSelectDir}: {
    savedDirs: IDirectoryEntry[],
    activeKey: string | null,
    onSelectDir: (dir: IDirectoryEntry) => void,
}) {
    if (savedDirs.length === 0) {
        return <div className={listStyles.container}>
            <span className={listStyles.emptyHint}>暂无已打开的目录</span>
        </div>;
    }
    return <div className={listStyles.container}>
        {savedDirs.map((dir, index) => {
            const isActive = dir.key === activeKey;
            return <div
                key={index}
                className={isActive ? listStyles.itemActive : listStyles.item}
                onClick={() => onSelectDir(dir)}
            >
                <FolderIcon sx={{
                    fontSize: '1rem',
                    color: isActive ? '#f0a800' : '#bdbdbd',
                    flexShrink: 0,
                }}/>
                <span className={listStyles.itemName}>{dir.name}</span>
            </div>;
        })}
    </div>;
}

const listStyles = {
    container: css`
        display: flex;
        flex-direction: column;
        padding: 0.25rem 0;
    `,
    emptyHint: css`
        color: #ccc;
        font-size: 0.72rem;
        padding: 0.6rem 0.75rem;
        font-style: italic;
    `,
    item: css`
        display: flex;
        align-items: center;
        gap: 0.4rem;
        padding: 0.45rem 0.75rem;
        cursor: pointer;
        font-size: 0.8rem;
        color: #555;
        border-radius: 4px;
        margin: 0 0.25rem;
        user-select: none;

        &:hover {
            background-color: #f0f0f0;
        }
    `,
    itemActive: css`
        display: flex;
        align-items: center;
        gap: 0.4rem;
        padding: 0.45rem 0.75rem;
        cursor: pointer;
        font-size: 0.8rem;
        color: var(--primary-color, #1976d2);
        background-color: rgba(25, 118, 210, 0.08);
        border-radius: 4px;
        margin: 0 0.25rem;
        font-weight: 500;
        user-select: none;
    `,
    itemName: css`
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
        min-width: 0;
    `,
}

