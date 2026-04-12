'use client';

import React, {useCallback, useEffect, useState} from "react";
import {
    clientEnumerateDirectory,
    clientGetDirectoryEntry,
    clientRequestFilePermission,
    clientSaveDirectoryEntry,
    clientVerifyFilePermission,
    IDirectoryEntry,
    IFSEntry,
} from "@/services/service";
import {isImageFile} from "@/utils/file";
import Button from "@mui/material/Button";
import FolderIcon from "@mui/icons-material/Folder";
import InsertDriveFileIcon from "@mui/icons-material/InsertDriveFile";
import {css} from "@/gen/styled/css";
import {NoData} from "@/components/empty";
import {useNavigate} from "react-router";

export function ConsoleFileMiddleBody({dirKey, lang}: {
    dirKey: string,
    lang: string,
}) {
    const navigate = useNavigate();
    const [fsEntries, setFsEntries] = useState<IFSEntry[] | undefined>();
    const [dirEntry, setDirEntry] = useState<IDirectoryEntry | undefined>();
    const [permissionState, setPermissionState] = useState<'checking' | 'granted' | 'denied'>('checking');

    const loadEntries = useCallback(async (entry: IDirectoryEntry) => {
        const children = await clientEnumerateDirectory(entry.dirHandle);
        setFsEntries(children);
    }, []);

    useEffect(() => {
        setFsEntries(undefined);
        setDirEntry(undefined);
        setPermissionState('checking');

        clientGetDirectoryEntry(dirKey).then(async (entry) => {
            setDirEntry(entry);
            const hasPermission = await clientVerifyFilePermission(entry);
            if (hasPermission) {
                setPermissionState('granted');
                await loadEntries(entry);
            } else {
                setPermissionState('denied');
            }
        }).catch(err => {
            console.error('加载目录失败', err);
        });
    }, [dirKey, loadEntries]);

    const handleRequestPermission = async () => {
        if (!dirEntry) return;
        const ok = await clientRequestFilePermission(dirEntry);
        if (ok) {
            setPermissionState('granted');
            await loadEntries(dirEntry);
        }
    };

    const handleNavigateToSubdir = useCallback(async (subdir: IFSEntry) => {
        const subDirKey = `${dirKey}/${subdir.name}`;
        await clientSaveDirectoryEntry({
            key: subDirKey,
            name: subdir.name,
            dirHandle: subdir.handle,
            isLocal: true,
        });
        navigate(`/${lang}/files?dirKey=${encodeURIComponent(subDirKey)}`);
    }, [dirKey, lang, navigate]);

    if (!dirEntry) {
        return <div className={fileStyles.middleBody}>
            <span>加载目录...</span>
        </div>;
    }

    if (permissionState === 'denied') {
        return <div className={fileStyles.middleBody}>
            <Button size={'small'} variant={'outlined'} onClick={handleRequestPermission}>
                点击授权访问「{dirEntry.name}」
            </Button>
        </div>;
    }

    if (permissionState === 'checking' || !fsEntries) {
        return <div className={fileStyles.middleBody}>
            <span>读取目录内容...</span>
        </div>;
    }

    if (fsEntries.length === 0) {
        return <NoData size={'large'}/>;
    }

    return <div className={fileStyles.middleBody}>
        {fsEntries.map((entry, index) => (
            <FSEntryCard
                key={index}
                entry={entry}
                onNavigate={handleNavigateToSubdir}
            />
        ))}
    </div>;
}

function FSEntryCard({entry, onNavigate}: {
    entry: IFSEntry,
    onNavigate: (entry: IFSEntry) => void,
}) {
    const [previewUrl, setPreviewUrl] = useState<string>('');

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

    if (entry.kind === 'directory') {
        return <div className={fileStyles.entryCard} onClick={() => onNavigate(entry)}>
            <FolderIcon sx={{fontSize: '3rem', color: '#f0c040'}}/>
            <span className={fileStyles.entryName}>{entry.name}</span>
        </div>;
    }

    return <div className={fileStyles.entryCard}>
        {previewUrl
            ? <img className={fileStyles.filePreview} src={previewUrl} alt={entry.name}/>
            : <InsertDriveFileIcon sx={{fontSize: '3rem', color: '#90a4ae'}}/>
        }
        <span className={fileStyles.entryName}>{entry.name}</span>
    </div>;
}

const fileStyles = {
    middleBody: css`
        display: grid;
        grid-template-columns: repeat(auto-fill, minmax(120px, 1fr));
        gap: 12px;
        width: 100%;
        padding: 0.5rem;
        box-sizing: border-box;
    `,
    entryCard: css`
        border: solid 1px #e0e0e0;
        border-radius: 8px;
        padding: 0.75rem 0.5rem;
        background-color: var(--background-color);
        box-shadow: 0 1px 3px rgba(0, 0, 0, 0.08);
        display: flex;
        flex-direction: column;
        align-items: center;
        gap: 0.4rem;
        cursor: pointer;
        user-select: none;

        &:hover {
            background-color: #f5f5f5;
            box-shadow: 0 3px 6px rgba(0, 0, 0, 0.12);
        }
    `,
    entryName: css`
        font-size: 0.7rem;
        text-align: center;
        word-break: break-all;
        max-width: 100%;
        overflow: hidden;
        display: -webkit-box;
        -webkit-line-clamp: 2;
        -webkit-box-orient: vertical;
    `,
    filePreview: css`
        height: 4rem;
        width: 4rem;
        object-fit: cover;
        border-radius: 4px;
    `,
}
