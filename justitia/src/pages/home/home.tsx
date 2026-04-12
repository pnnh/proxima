import React, {useCallback, useEffect, useState} from 'react'
import {JAPageLayout} from "@/layout/layout";
import {useNavigate, useParams, useSearchParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "../notFound";
import {transKey} from "@/locales/normal";
import {css} from "@/gen/styled/css";
import {DirectoryGrid, DirectoryList} from "@/pages/home/directory";
import {ConsoleDirectoryFilterBar} from "@/pages/home/filter";
import {
    clientEnumerateDirectory,
    clientGetDirectoryEntry,
    clientLoadDirectoryEntries,
    clientRequestFilePermission,
    clientSaveDirectoryEntry,
    clientSaveFileEntry,
    clientVerifyFilePermission,
    IDirectoryEntry,
    IFileEntry,
    IFSEntry,
} from "@/services/service";
import {searchService} from "@/services/search";
import {getFileExt} from "@/utils/file";
import HomeIcon from "@mui/icons-material/Home";
import NavigateNextIcon from "@mui/icons-material/NavigateNext";

export default function JAHomePage() {
    const {lang: rawLang} = useParams();
    const lang = rawLang ? rawLang : getTargetLang(navigator.language, defaultLanguage);
    const navigate = useNavigate();
    const [searchParams] = useSearchParams();

    // pathStack[0] = root dir, last = current dir being viewed
    const [pathStack, setPathStack] = useState<IDirectoryEntry[]>([]);
    // backHistory stores previous pathStack snapshots for "返回" navigation
    const [backHistory, setBackHistory] = useState<IDirectoryEntry[][]>([]);
    // savedDirs: all root directories the user has ever opened (persisted in IDB)
    const [savedDirs, setSavedDirs] = useState<IDirectoryEntry[]>([]);
    const [fsEntries, setFsEntries] = useState<IFSEntry[] | undefined>();
    const [permissionState, setPermissionState] = useState<'idle' | 'checking' | 'granted' | 'denied'>('idle');
    const [loading, setLoading] = useState(false);

    const currentDirEntry = pathStack.length > 0 ? pathStack[pathStack.length - 1] : null;
    const canGoBack = backHistory.length > 0;
    const canGoUp = pathStack.length > 1;
    const activeRootKey = pathStack[0]?.key ?? null;

    const loadDirContents = useCallback(async (entry: IDirectoryEntry) => {
        setLoading(true);
        setFsEntries(undefined);
        try {
            const children = await clientEnumerateDirectory(entry.dirHandle);
            setFsEntries(children);
            // Background index for search — never blocks the UI
            const indexEntries = children.map(e => ({
                name: e.name,
                path: `${entry.key}/${e.name}`,
                kind: e.kind,
                ext: e.kind === 'file' ? getFileExt(e.name) : '',
            }));
            searchService.indexFiles(entry.key, indexEntries)
                .catch(err => console.warn('File indexing failed:', err));
            // Background: read file sizes for size-based search filtering
            const fileEntries = children.filter(e => e.kind === 'file');
            if (fileEntries.length > 0) {
                Promise.all(fileEntries.map(async (e) => {
                    try {
                        const file = await (e.handle as FileSystemFileHandle).getFile();
                        return {path: `${entry.key}/${e.name}`, size: file.size};
                    } catch {
                        return {path: `${entry.key}/${e.name}`, size: 0};
                    }
                })).then(sizes => {
                    searchService.updateFileSizes(sizes)
                        .catch(err => console.warn('Size indexing failed:', err));
                }).catch(() => {});
            }
        } catch (err) {
            console.error('枚举目录内容失败', err);
        } finally {
            setLoading(false);
        }
    }, []);

    // On mount: restore last opened root directory from IndexedDB
    useEffect(() => {
        if (!isSupportedLanguage(lang)) return;
        document.documentElement.lang = lang;
        document.title = transKey(lang, 'ProductTitle');
        const descEl = document.querySelector('meta[name="description"]');
        if (descEl) descEl.setAttribute('content', transKey(lang, 'ToolDesc'));

        const requestedDirKey = searchParams.get('dirKey');
        clientLoadDirectoryEntries().then(async (dirEntries) => {
            setSavedDirs(dirEntries);
            // Pick which directory to open: URL ?dirKey param takes precedence
            let targetEntry: IDirectoryEntry | null = null;
            if (requestedDirKey) {
                targetEntry = dirEntries.find(e => e.key === requestedDirKey) ?? null;
                if (!targetEntry) {
                    try { targetEntry = await clientGetDirectoryEntry(requestedDirKey); } catch { /* not found */ }
                }
            }
            if (!targetEntry && dirEntries.length > 0) {
                targetEntry = dirEntries[dirEntries.length - 1];
            }
            if (!targetEntry) return;
            setPermissionState('checking');
            const hasPermission = await clientVerifyFilePermission(targetEntry);
            if (hasPermission) {
                setPathStack([targetEntry]);
                setPermissionState('granted');
                await loadDirContents(targetEntry);
            } else {
                setPathStack([targetEntry]);
                setPermissionState('denied');
            }
        }).catch(() => {/* no saved dirs — that's fine */});
    }, [lang, loadDirContents, searchParams]);

    // User picked a new root directory via the file picker — clears all history
    const handleDirectoryOpened = useCallback(async (entry: IDirectoryEntry) => {
        setBackHistory([]);
        setPathStack([entry]);
        setPermissionState('granted');
        await loadDirContents(entry);
        // Refresh saved dirs list (entry was already saved to IDB by clientOpenDirectory)
        const dirs = await clientLoadDirectoryEntries();
        setSavedDirs(dirs);
    }, [loadDirContents]);

    // User clicked an entry in the left sidebar directory list
    const handleSelectSavedDir = useCallback(async (dir: IDirectoryEntry) => {
        if (dir.key === activeRootKey) return; // already viewing this root
        setBackHistory([]);
        setPathStack([dir]);
        setPermissionState('checking');
        const hasPermission = await clientVerifyFilePermission(dir);
        if (hasPermission) {
            setPermissionState('granted');
            await loadDirContents(dir);
        } else {
            setPermissionState('denied');
        }
    }, [activeRootKey, loadDirContents]);

    // User clicked a subdirectory card — navigate into it, save current state to history
    const handleEnterSubdir = useCallback(async (subdir: IFSEntry) => {
        const parentKey = pathStack[pathStack.length - 1].key;
        const subDirKey = `${parentKey}/${subdir.name}`;
        const subDirEntry: IDirectoryEntry = {
            key: subDirKey,
            name: subdir.name,
            dirHandle: subdir.handle,
            isLocal: true,
        };
        await clientSaveDirectoryEntry(subDirEntry);
        setBackHistory(prev => [...prev, pathStack]);
        setPathStack(prev => [...prev, subDirEntry]);
        await loadDirContents(subDirEntry);
    }, [pathStack, loadDirContents]);

    // User clicked a breadcrumb segment — navigate back to that level, save current state to history
    const handleBreadcrumbNavigate = useCallback(async (index: number) => {
        if (index === pathStack.length - 1) return;
        const newPathStack = pathStack.slice(0, index + 1);
        setBackHistory(prev => [...prev, pathStack]);
        setPathStack(newPathStack);
        await loadDirContents(newPathStack[newPathStack.length - 1]);
    }, [pathStack, loadDirContents]);

    // "上级" button — go to parent directory, saves current state to history
    const handleGoUp = useCallback(async () => {
        if (pathStack.length <= 1) return;
        const newPathStack = pathStack.slice(0, -1);
        setBackHistory(prev => [...prev, pathStack]);
        setPathStack(newPathStack);
        await loadDirContents(newPathStack[newPathStack.length - 1]);
    }, [pathStack, loadDirContents]);

    // "返回" button — restore the previous pathStack snapshot
    const handleBack = useCallback(async () => {
        if (backHistory.length === 0) return;
        const prevPathStack = backHistory[backHistory.length - 1];
        setBackHistory(prev => prev.slice(0, -1));
        setPathStack(prevPathStack);
        if (prevPathStack.length > 0) {
            await loadDirContents(prevPathStack[prevPathStack.length - 1]);
        } else {
            setFsEntries(undefined);
        }
    }, [backHistory, loadDirContents]);

    // User clicked the permission grant button
    const handleGrantPermission = useCallback(async () => {
        if (!currentDirEntry) return;
        const ok = await clientRequestFilePermission(currentDirEntry);
        if (ok) {
            setPermissionState('granted');
            await loadDirContents(currentDirEntry);
        }
    }, [currentDirEntry, loadDirContents]);

    // Navigate to a directory by its IDB key — called from search result clicks
    const handleNavigateToDir = useCallback(async (dirKey: string) => {
        try {
            const dirEntry = await clientGetDirectoryEntry(dirKey);
            setBackHistory([]);
            setPathStack([dirEntry]);
            setPermissionState('checking');
            const hasPermission = await clientVerifyFilePermission(dirEntry);
            if (hasPermission) {
                setPermissionState('granted');
                await loadDirContents(dirEntry);
            } else {
                setPermissionState('denied');
            }
        } catch (err) {
            console.error('Search result navigation failed:', err);
        }
    }, [loadDirContents]);

    // User double-clicked a file card — persist the file entry and navigate to preview
    const handleOpenFile = useCallback(async (file: IFSEntry) => {
        if (!currentDirEntry) return;
        const fileKey = `file-${currentDirEntry.key}/${file.name}`;
        const fileEntry: IFileEntry = {
            key: fileKey,
            name: file.name,
            fileHandle: file.handle,
            parentDirKey: currentDirEntry.key,
        };
        await clientSaveFileEntry(fileEntry);
        navigate(`/${lang}/preview?fileKey=${encodeURIComponent(fileKey)}`);
    }, [currentDirEntry, lang, navigate]);

    if (!isSupportedLanguage(lang) && rawLang !== undefined) {
        return <NotFoundPage/>;
    }

    return <JAPageLayout lang={lang}>
        <div className={pageStyles.consolePage}>

            {/* ── Top filter / action bar ── */}
            <div className={pageStyles.filterBar}>
                <ConsoleDirectoryFilterBar
                    lang={lang}
                    keyword={''}
                    canGoBack={canGoBack}
                    canGoUp={canGoUp}
                    onGoBack={handleBack}
                    onGoUp={handleGoUp}
                    onDirectoryOpened={handleDirectoryOpened}
                    onNavigateToDir={handleNavigateToDir}
                />
            </div>

            {/* ── Two-column content area ── */}
            <div className={pageStyles.contentArea}>

                {/* Left sidebar: saved root directory list */}
                <div className={pageStyles.sideBar}>
                    <div className={pageStyles.sideBarHeader}>目录</div>
                    <DirectoryList
                        savedDirs={savedDirs}
                        activeKey={activeRootKey}
                        onSelectDir={handleSelectSavedDir}
                    />
                </div>

                {/* Right panel: directory content grid */}
                <div className={pageStyles.mainPanel}>
                    <DirectoryGrid
                        fsEntries={fsEntries}
                        currentDirEntry={currentDirEntry}
                        permissionState={permissionState}
                        loading={loading}
                        onEnterDir={handleEnterSubdir}
                        onGrantPermission={handleGrantPermission}
                        onOpenFile={handleOpenFile}
                    />
                </div>

            </div>

            {/* ── Bottom status bar ── */}
            <div className={pageStyles.statusBar}>
                <span className={pageStyles.statusIcon}>
                    <HomeIcon sx={{fontSize: '0.9rem', verticalAlign: 'middle'}}/>
                </span>
                {pathStack.length === 0
                    ? <span className={pageStyles.statusHint}>未选择目录</span>
                    : <span className={pageStyles.breadcrumb}>
                        {pathStack.map((entry, index) => {
                            const isLast = index === pathStack.length - 1;
                            const label = index === 0 ? `root://${entry.name}` : entry.name;
                            return <React.Fragment key={index}>
                                {index > 0 && (
                                    <NavigateNextIcon sx={{
                                        fontSize: '0.85rem',
                                        verticalAlign: 'middle',
                                        opacity: 0.4,
                                        flexShrink: 0,
                                    }}/>
                                )}
                                <span
                                    className={isLast ? pageStyles.breadcrumbCurrent : pageStyles.breadcrumbLink}
                                    onClick={isLast ? undefined : () => handleBreadcrumbNavigate(index)}
                                >{label}</span>
                            </React.Fragment>;
                        })}
                    </span>
                }
            </div>

        </div>
    </JAPageLayout>
}

const pageStyles = {
    consolePage: css`
        display: flex;
        flex-direction: column;
        height: 100%;
        width: 100%;
        overflow: hidden;
    `,
    filterBar: css`
        flex-shrink: 0;
    `,
    contentArea: css`
        flex: 1;
        min-height: 0;
        display: flex;
        flex-direction: row;
        overflow: hidden;
    `,
    sideBar: css`
        width: 200px;
        flex-shrink: 0;
        border-right: solid 1px #e0e0e0;
        overflow-y: auto;
        overflow-x: hidden;
        scrollbar-width: thin;
        background-color: var(--background-color);
    `,
    sideBarHeader: css`
        font-size: 0.72rem;
        font-weight: 600;
        color: #999;
        letter-spacing: 0.05em;
        text-transform: uppercase;
        padding: 0.6rem 0.75rem 0.25rem;
        user-select: none;
    `,
    mainPanel: css`
        flex: 1;
        min-width: 0;
        overflow-y: auto;
        overflow-x: hidden;
        scrollbar-width: thin;
    `,
    statusBar: css`
        flex-shrink: 0;
        display: flex;
        align-items: center;
        gap: 0.3rem;
        height: 1.75rem;
        padding: 0 0.75rem;
        border-top: solid 1px #e0e0e080;
        background-color: var(--background-color);
        font-size: 0.75rem;
        line-height: 1.75rem;
        color: #666;
        user-select: none;
        overflow: hidden;
        white-space: nowrap;
    `,
    statusIcon: css`
        display: flex;
        align-items: center;
        color: #aaa;
        flex-shrink: 0;
    `,
    statusHint: css`
        color: #bbb;
        font-style: italic;
    `,
    breadcrumb: css`
        display: flex;
        align-items: center;
        gap: 0.05rem;
        overflow: hidden;
    `,
    breadcrumbLink: css`
        cursor: pointer;
        color: var(--primary-color, #1976d2);
        flex-shrink: 0;
        &:hover {
            text-decoration: underline;
        }
    `,
    breadcrumbCurrent: css`
        color: #444;
        font-weight: 500;
        overflow: hidden;
        text-overflow: ellipsis;
    `,
}
