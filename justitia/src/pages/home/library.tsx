'use client'

import React from "react";
import FolderIcon from "@mui/icons-material/Folder";
import {clientRequestFilePermission, clientSaveDirectoryEntry, IDirectoryEntry, IFSEntry} from "@/services/service";
import {css} from "@/gen/styled/css";
import Button from "@mui/material/Button";
import {useNavigate} from "react-router";

export function ConsoleDirectoryMiddleBody({lang, subdirs, rootDirEntry, permissionNeeded, onPermissionGranted}: {
    lang: string,
    subdirs: IFSEntry[],
    rootDirEntry: IDirectoryEntry | null,
    permissionNeeded: boolean,
    onPermissionGranted: (entry: IDirectoryEntry) => void,
}) {
    const navigate = useNavigate();

    if (!rootDirEntry) {
        return <div className={directoryStyles.dirBody}>
            <span className={directoryStyles.emptyHint}>请点击「打开目录」选择一个本地目录</span>
        </div>;
    }

    if (permissionNeeded) {
        return <div className={directoryStyles.dirBody}>
            <Button size={'small'} variant={'outlined'} onClick={() => {
                clientRequestFilePermission(rootDirEntry).then(ok => {
                    if (ok) onPermissionGranted(rootDirEntry);
                }).catch(err => console.error('Permission request failed', err));
            }}>
                点击授权访问「{rootDirEntry.name}」
            </Button>
        </div>;
    }

    if (subdirs.length === 0) {
        return <div className={directoryStyles.dirBody}>
            <span className={directoryStyles.emptyHint}>「{rootDirEntry.name}」中没有子目录</span>
        </div>;
    }

    const handleSubdirClick = async (subdir: IFSEntry) => {
        const subDirKey = `${rootDirEntry.key}/${subdir.name}`;
        await clientSaveDirectoryEntry({
            key: subDirKey,
            name: subdir.name,
            dirHandle: subdir.handle,
            isLocal: true,
        });
        navigate(`/${lang}/files?dirKey=${encodeURIComponent(subDirKey)}`);
    };

    return <div className={directoryStyles.dirBody}>
        {subdirs.map((subdir, index) => (
            <div
                key={index}
                className={directoryStyles.dirCard}
                onClick={() => handleSubdirClick(subdir)}
            >
                <FolderIcon sx={{fontSize: '2.5rem', color: '#f0c040'}}/>
                <span className={directoryStyles.dirName}>{subdir.name}</span>
            </div>
        ))}
    </div>;
}

const directoryStyles = {
    dirBody: css`
        display: grid;
        grid-template-columns: repeat(auto-fill, minmax(120px, 1fr));
        gap: 12px;
        margin-top: 1rem;
        padding: 0.5rem;
    `,
    dirCard: css`
        border: solid 1px #e0e0e0;
        border-radius: 8px;
        padding: 1rem 0.5rem;
        background-color: var(--background-color);
        box-shadow: 0 1px 3px rgba(0,0,0,0.08);
        display: flex;
        flex-direction: column;
        align-items: center;
        gap: 0.4rem;
        cursor: pointer;
        user-select: none;

        &:hover {
            background-color: #f5f5f5;
            box-shadow: 0 3px 6px rgba(0,0,0,0.12);
        }
    `,
    dirName: css`
        font-size: 0.75rem;
        text-align: center;
        word-break: break-all;
        max-width: 100%;
        overflow: hidden;
        display: -webkit-box;
        -webkit-line-clamp: 2;
        -webkit-box-orient: vertical;
    `,
    emptyHint: css`
        color: #999;
        font-size: 0.875rem;
        grid-column: 1 / -1;
    `
}
