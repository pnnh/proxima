'use client'

import React, {useCallback, useEffect, useRef, useState} from 'react';
import {useNavigate, useParams, useSearchParams} from 'react-router';
import {JAPageLayout} from '@/layout/layout';
import {css} from '@/gen/styled/css';
import {clientLoadDirectoryEntries, IDirectoryEntry} from '@/services/service';
import {searchService, ISearchResult, ISearchFilters} from '@/services/search';
import {defaultLanguage, getTargetLang} from '@/locales/language';
import {isImageFile, isTextFile} from '@/utils/file';
import Checkbox from '@mui/material/Checkbox';
import FormControlLabel from '@mui/material/FormControlLabel';
import CircularProgress from '@mui/material/CircularProgress';
import Divider from '@mui/material/Divider';
import IconButton from '@mui/material/IconButton';
import Tooltip from '@mui/material/Tooltip';
import ArrowBackIcon from '@mui/icons-material/ArrowBack';
import SearchIcon from '@mui/icons-material/Search';
import SearchOffIcon from '@mui/icons-material/SearchOff';
import FolderIcon from '@mui/icons-material/Folder';
import InsertDriveFileIcon from '@mui/icons-material/InsertDriveFile';
import ImageIcon from '@mui/icons-material/Image';
import ArticleIcon from '@mui/icons-material/Article';
import HomeIcon from '@mui/icons-material/Home';

// ── Helper ────────────────────────────────────────────────────────────────────

/** Strip the "dir-" prefix and convert "/" to " › " for readability */
const formatPath = (path: string) => path.replace(/^dir-/, '').replace(/\//g, ' › ');

// ── Search Result Card ─────────────────────────────────────────────────────────

function SearchResultCard({result, onOpen}: {result: ISearchResult; onOpen: (r: ISearchResult) => void}) {
    const isDir = result.kind === 'directory';
    const isImg = !isDir && isImageFile(result.name);
    const isTxt = !isDir && !isImg && isTextFile(result.name);

    const icon = isDir
        ? <FolderIcon sx={{fontSize: '2.5rem', color: '#f0c040'}}/>
        : isImg
            ? <ImageIcon sx={{fontSize: '2.5rem', color: '#42a5f5'}}/>
            : isTxt
                ? <ArticleIcon sx={{fontSize: '2.5rem', color: '#66bb6a'}}/>
                : <InsertDriveFileIcon sx={{fontSize: '2.5rem', color: '#90a4ae'}}/>;

    return <div
        className={searchStyles.card}
        onDoubleClick={() => onOpen(result)}
        title={`${result.name}\n${formatPath(result.path)}`}
    >
        {icon}
        <span className={searchStyles.cardName}>{result.name}</span>
        <span className={searchStyles.cardPath}>{formatPath(result.dir_key)}</span>
    </div>;
}

// ── Search Results Grid ────────────────────────────────────────────────────────

function SearchResultGrid({results, searching, hasMore, query}: {
    results: ISearchResult[];
    searching: boolean;
    hasMore: boolean;
    query: string;
}) {
    if (searching) {
        return <div className={searchStyles.centerHint}>
            <CircularProgress size={24} sx={{color: '#1976d2'}}/>
            <span className={searchStyles.hintText}>搜索中...</span>
        </div>;
    }
    if (!query.trim()) {
        return <div className={searchStyles.centerHint}>
            <SearchIcon sx={{fontSize: '2.5rem', color: '#ddd'}}/>
            <span className={searchStyles.hintText}>输入关键词开始搜索</span>
        </div>;
    }
    if (results.length === 0) {
        return <div className={searchStyles.centerHint}>
            <SearchOffIcon sx={{fontSize: '2.5rem', color: '#ddd'}}/>
            <span className={searchStyles.hintText}>暂无搜索结果</span>
        </div>;
    }
    return <div className={searchStyles.gridWrapper}>
        {/* This component only renders the grid; navigation is handled by parent */}
        {hasMore && (
            <div className={searchStyles.overflowHint}>
                已显示前 256 条结果，请优化搜索条件以获取更精确的结果
            </div>
        )}
    </div>;
}

// ── Filter Section (type + size) ───────────────────────────────────────────────

type TypeKey = 'text' | 'image' | 'other';
type SizeKey = 'small' | 'medium' | 'large';

function FilterPanel({
    allTypes, checkedTypes, onToggleAllTypes, onToggleType,
    allSizes, checkedSizes, onToggleAllSizes, onToggleSize,
}: {
    allTypes: boolean; checkedTypes: Set<TypeKey>;
    onToggleAllTypes: () => void; onToggleType: (t: TypeKey) => void;
    allSizes: boolean; checkedSizes: Set<SizeKey>;
    onToggleAllSizes: () => void; onToggleSize: (s: SizeKey) => void;
}) {
    const typeOptions: {key: TypeKey; label: string}[] = [
        {key: 'text', label: '文本'},
        {key: 'image', label: '图片'},
        {key: 'other', label: '其它'},
    ];
    const sizeOptions: {key: SizeKey; label: string; hint: string}[] = [
        {key: 'small', label: '小', hint: '< 100 KB'},
        {key: 'medium', label: '中', hint: '100 KB – 10 MB'},
        {key: 'large', label: '大', hint: '> 10 MB'},
    ];

    return <div className={searchStyles.filterPanel}>
        <div className={searchStyles.filterSection}>
            <div className={searchStyles.filterSectionTitle}>文件类型</div>
            <FormControlLabel
                control={<Checkbox size="small" checked={allTypes} onChange={onToggleAllTypes}/>}
                label={<span className={searchStyles.filterLabel}>全部</span>}
                className={searchStyles.filterRow}
            />
            {typeOptions.map(o => (
                <FormControlLabel
                    key={o.key}
                    control={
                        <Checkbox
                            size="small"
                            disabled={allTypes}
                            checked={allTypes || checkedTypes.has(o.key)}
                            onChange={() => onToggleType(o.key)}
                        />
                    }
                    label={<span className={searchStyles.filterLabel}>{o.label}</span>}
                    className={searchStyles.filterRow}
                />
            ))}
        </div>

        <Divider sx={{my: 1}}/>

        <div className={searchStyles.filterSection}>
            <div className={searchStyles.filterSectionTitle}>文件大小</div>
            <FormControlLabel
                control={<Checkbox size="small" checked={allSizes} onChange={onToggleAllSizes}/>}
                label={<span className={searchStyles.filterLabel}>全部</span>}
                className={searchStyles.filterRow}
            />
            {sizeOptions.map(o => (
                <FormControlLabel
                    key={o.key}
                    control={
                        <Checkbox
                            size="small"
                            disabled={allSizes}
                            checked={allSizes || checkedSizes.has(o.key)}
                            onChange={() => onToggleSize(o.key)}
                        />
                    }
                    label={
                        <span className={searchStyles.filterLabel}>
                            {o.label}
                            <span className={searchStyles.filterHint}>{o.hint}</span>
                        </span>
                    }
                    className={searchStyles.filterRow}
                />
            ))}
        </div>
    </div>;
}

// ── Main Page ──────────────────────────────────────────────────────────────────

export default function JASearchPage() {
    const {lang: rawLang} = useParams();
    const lang = rawLang ? rawLang : getTargetLang(navigator.language, defaultLanguage);
    const [urlSearchParams] = useSearchParams();
    const navigate = useNavigate();

    const initialQuery = urlSearchParams.get('q') ?? '';
    const [query, setQuery] = useState(initialQuery);
    const [results, setResults] = useState<ISearchResult[]>([]);
    const [searching, setSearching] = useState(false);
    const [hasMore, setHasMore] = useState(false);

    const [savedDirs, setSavedDirs] = useState<IDirectoryEntry[]>([]);

    // ── Directory filter ────────────────────────────────────────────────────
    const [allDirsSelected, setAllDirsSelected] = useState(true);
    const [checkedDirKeys, setCheckedDirKeys] = useState<Set<string>>(new Set());

    // ── Type filter ─────────────────────────────────────────────────────────
    const [allTypesSelected, setAllTypesSelected] = useState(true);
    const [checkedTypes, setCheckedTypes] = useState<Set<TypeKey>>(new Set());

    // ── Size filter ─────────────────────────────────────────────────────────
    const [allSizesSelected, setAllSizesSelected] = useState(true);
    const [checkedSizes, setCheckedSizes] = useState<Set<SizeKey>>(new Set());

    const debounceRef = useRef<ReturnType<typeof setTimeout> | null>(null);

    useEffect(() => {
        clientLoadDirectoryEntries().then(dirs => setSavedDirs(dirs)).catch(() => {});
    }, []);

    // ── Core search ─────────────────────────────────────────────────────────
    const runSearch = useCallback(async (q: string, filters: ISearchFilters) => {
        if (!q.trim()) {
            setResults([]);
            setHasMore(false);
            return;
        }
        setSearching(true);
        try {
            // Fetch 257 to detect "more than 256"
            const res = await searchService.searchFilesFiltered(q, filters, 257);
            setHasMore(res.length > 256);
            setResults(res.slice(0, 256));
        } catch (err) {
            console.error('Search failed:', err);
        } finally {
            setSearching(false);
        }
    }, []);

    const buildFilters = useCallback((): ISearchFilters => ({
        dirKeys: allDirsSelected ? undefined : Array.from(checkedDirKeys),
        types: allTypesSelected ? undefined : Array.from(checkedTypes),
        sizes: allSizesSelected ? undefined : Array.from(checkedSizes),
    }), [allDirsSelected, checkedDirKeys, allTypesSelected, checkedTypes, allSizesSelected, checkedSizes]);

    // Initial search on mount
    useEffect(() => {
        if (initialQuery.trim()) {
            runSearch(initialQuery, {});
        }
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, []);

    // Re-run search when filters change
    useEffect(() => {
        if (query.trim()) {
            runSearch(query, buildFilters());
        }
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [allDirsSelected, checkedDirKeys, allTypesSelected, checkedTypes, allSizesSelected, checkedSizes]);

    const handleQueryChange = (newQ: string) => {
        setQuery(newQ);
        if (debounceRef.current) clearTimeout(debounceRef.current);
        debounceRef.current = setTimeout(() => {
            runSearch(newQ, buildFilters());
        }, 280);
    };

    // ── Directory filter handlers ────────────────────────────────────────────
    const handleToggleAllDirs = () => setAllDirsSelected(v => !v);
    const handleToggleDir = (key: string) => {
        setAllDirsSelected(false);
        setCheckedDirKeys(prev => {
            const next = new Set(prev);
            if (next.has(key)) next.delete(key); else next.add(key);
            return next;
        });
    };

    // ── Type filter handlers ─────────────────────────────────────────────────
    const handleToggleAllTypes = () => setAllTypesSelected(v => !v);
    const handleToggleType = (t: TypeKey) => {
        setAllTypesSelected(false);
        setCheckedTypes(prev => {
            const next = new Set(prev);
            if (next.has(t)) next.delete(t); else next.add(t);
            return next;
        });
    };

    // ── Size filter handlers ─────────────────────────────────────────────────
    const handleToggleAllSizes = () => setAllSizesSelected(v => !v);
    const handleToggleSize = (s: SizeKey) => {
        setAllSizesSelected(false);
        setCheckedSizes(prev => {
            const next = new Set(prev);
            if (next.has(s)) next.delete(s); else next.add(s);
            return next;
        });
    };

    // ── Result click ─────────────────────────────────────────────────────────
    const handleOpenResult = useCallback((result: ISearchResult) => {
        navigate(`/${lang}?dirKey=${encodeURIComponent(result.dir_key)}`);
    }, [lang, navigate]);

    // ── Render ───────────────────────────────────────────────────────────────
    return <JAPageLayout lang={lang}>
        <div className={searchStyles.page}>

            {/* ── Top toolbar ── */}
            <div className={searchStyles.toolbar}>
                <div className={searchStyles.toolbarLeft}>
                    <Tooltip title="返回" arrow>
                        <IconButton size="small" onClick={() => navigate(-1)}
                                    sx={{color: 'var(--text-color, #333)'}}>
                            <ArrowBackIcon fontSize="small"/>
                        </IconButton>
                    </Tooltip>
                    <SearchIcon sx={{fontSize: '1rem', color: '#90a4ae', flexShrink: 0}}/>
                    <span className={searchStyles.toolbarTitle}>搜索结果</span>
                </div>
                <div className={searchStyles.toolbarRight}>
                    <div className={searchStyles.searchBox}>
                        <input
                            autoFocus
                            placeholder="搜索文件..."
                            maxLength={128}
                            value={query}
                            onChange={e => handleQueryChange(e.target.value)}
                            onKeyDown={e => {
                                if (e.key === 'Enter' && query.trim()) runSearch(query, buildFilters());
                                if (e.key === 'Escape') navigate(-1);
                            }}
                        />
                        {searching
                            ? <CircularProgress size={13} sx={{flexShrink: 0, color: '#1976d2'}}/>
                            : <SearchIcon fontSize="small" sx={{flexShrink: 0, color: '#c0c0c0'}}/>
                        }
                    </div>
                </div>
            </div>

            {/* ── Three-column content area ── */}
            <div className={searchStyles.contentArea}>

                {/* Left: directory filter */}
                <div className={searchStyles.leftPanel}>
                    <div className={searchStyles.panelHeader}>搜索位置</div>
                    <div className={searchStyles.dirList}>
                        <FormControlLabel
                            control={<Checkbox size="small" checked={allDirsSelected} onChange={handleToggleAllDirs}/>}
                            label={<span className={searchStyles.filterLabel}>全部</span>}
                            className={searchStyles.filterRow}
                            sx={{mx: 0, px: '0.5rem'}}
                        />
                        {savedDirs.map((dir, i) => (
                            <FormControlLabel
                                key={i}
                                control={
                                    <Checkbox
                                        size="small"
                                        checked={allDirsSelected || checkedDirKeys.has(dir.key)}
                                        onChange={() => handleToggleDir(dir.key)}
                                    />
                                }
                                label={
                                    <span className={searchStyles.dirLabel}>
                                        <FolderIcon sx={{fontSize: '0.85rem', color: '#f0a800', flexShrink: 0}}/>
                                        <span className={searchStyles.dirLabelText}>{dir.name}</span>
                                    </span>
                                }
                                className={searchStyles.filterRow}
                                sx={{mx: 0, px: '0.5rem'}}
                            />
                        ))}
                        {savedDirs.length === 0 && (
                            <span className={searchStyles.emptyHint}>暂无已打开的目录</span>
                        )}
                    </div>
                </div>

                {/* Middle: results grid */}
                <div className={searchStyles.mainPanel}>
                    {(searching || !query.trim() || results.length === 0)
                        ? <SearchResultGrid results={results} searching={searching} hasMore={hasMore} query={query}/>
                        : <div className={searchStyles.gridWrapper}>
                            {hasMore && (
                                <div className={searchStyles.overflowHint}>
                                    已显示前 256 条结果，请优化搜索条件以获取更精确的结果
                                </div>
                            )}
                            <div className={searchStyles.grid}>
                                {results.map((r, i) => (
                                    <SearchResultCard key={i} result={r} onOpen={handleOpenResult}/>
                                ))}
                            </div>
                        </div>
                    }
                </div>

                {/* Right: type + size filter */}
                <div className={searchStyles.rightPanel}>
                    <div className={searchStyles.panelHeader}>筛选条件</div>
                    <FilterPanel
                        allTypes={allTypesSelected}
                        checkedTypes={checkedTypes}
                        onToggleAllTypes={handleToggleAllTypes}
                        onToggleType={handleToggleType}
                        allSizes={allSizesSelected}
                        checkedSizes={checkedSizes}
                        onToggleAllSizes={handleToggleAllSizes}
                        onToggleSize={handleToggleSize}
                    />
                </div>

            </div>

            {/* ── Bottom status bar ── */}
            <div className={searchStyles.statusBar}>
                <span className={searchStyles.statusIcon}>
                    <HomeIcon sx={{fontSize: '0.9rem', verticalAlign: 'middle'}}/>
                </span>
                {query.trim()
                    ? <span>
                        搜索 &ldquo;{query}&rdquo;
                        {!searching && <> · 找到 <strong>{results.length}</strong> 条结果{hasMore && '（仅显示前 256 条）'}</>}
                    </span>
                    : <span className={searchStyles.statusHint}>请输入搜索关键词</span>
                }
            </div>

        </div>
    </JAPageLayout>;
}

// ── Styles ─────────────────────────────────────────────────────────────────────

const searchStyles = {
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
    `,
    toolbarTitle: css`
        font-size: 0.875rem;
        font-weight: 500;
        color: inherit;
        white-space: nowrap;
    `,
    toolbarRight: css`
        display: flex;
        align-items: center;
        gap: 0.5rem;
    `,
    searchBox: css`
        border: solid 1px #e0e0e0;
        border-radius: 20px;
        height: 28px;
        width: 260px;
        display: flex;
        flex-direction: row;
        gap: 0.35rem;
        align-items: center;
        padding: 0 0.6rem;
        transition: border-color 0.2s, box-shadow 0.2s;

        &:focus-within {
            border-color: #1976d2;
            box-shadow: 0 0 0 2px rgba(25,118,210,0.12);
        }

        & input {
            border: none;
            outline: none;
            flex-grow: 1;
            background: transparent;
            font-size: 0.8rem;
            color: inherit;
        }
    `,
    contentArea: css`
        flex: 1;
        min-height: 0;
        display: flex;
        flex-direction: row;
        overflow: hidden;
    `,
    leftPanel: css`
        width: 200px;
        flex-shrink: 0;
        border-right: solid 1px #e0e0e0;
        overflow-y: auto;
        overflow-x: hidden;
        scrollbar-width: thin;
        background-color: var(--background-color);
    `,
    rightPanel: css`
        width: 180px;
        flex-shrink: 0;
        border-left: solid 1px #e0e0e0;
        overflow-y: auto;
        overflow-x: hidden;
        scrollbar-width: thin;
        background-color: var(--background-color);
    `,
    mainPanel: css`
        flex: 1;
        min-width: 0;
        overflow-y: auto;
        overflow-x: hidden;
        scrollbar-width: thin;
    `,
    panelHeader: css`
        font-size: 0.72rem;
        font-weight: 600;
        color: #999;
        letter-spacing: 0.05em;
        text-transform: uppercase;
        padding: 0.6rem 0.75rem 0.25rem;
        user-select: none;
    `,
    dirList: css`
        display: flex;
        flex-direction: column;
        padding: 0.1rem 0;
    `,
    filterPanel: css`
        padding: 0.25rem 0.5rem 0.5rem;
    `,
    filterSection: css`
        display: flex;
        flex-direction: column;
        gap: 0;
    `,
    filterSectionTitle: css`
        font-size: 0.7rem;
        font-weight: 600;
        color: #aaa;
        letter-spacing: 0.04em;
        text-transform: uppercase;
        padding: 0.4rem 0.25rem 0.1rem;
        user-select: none;
    `,
    filterRow: css`
        margin: 0 !important;
    `,
    filterLabel: css`
        font-size: 0.8rem;
        color: #444;
        display: flex;
        align-items: center;
        gap: 0.25rem;
        line-height: 1.4;
    `,
    filterHint: css`
        font-size: 0.65rem;
        color: #aaa;
        margin-left: 0.3rem;
    `,
    dirLabel: css`
        display: flex;
        align-items: center;
        gap: 0.3rem;
        font-size: 0.8rem;
        color: #444;
        min-width: 0;
    `,
    dirLabelText: css`
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
    `,
    emptyHint: css`
        color: #ccc;
        font-size: 0.72rem;
        padding: 0.5rem 0.75rem;
        font-style: italic;
    `,
    centerHint: css`
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
        height: 100%;
        gap: 0.75rem;
    `,
    hintText: css`
        color: #bbb;
        font-size: 0.875rem;
    `,
    gridWrapper: css`
        display: flex;
        flex-direction: column;
        width: 100%;
    `,
    overflowHint: css`
        font-size: 0.75rem;
        color: #f57c00;
        background-color: #fff3e0;
        padding: 0.5rem 0.75rem;
        border-bottom: solid 1px #ffe0b2;
        text-align: center;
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
        gap: 0.3rem;
        cursor: pointer;
        user-select: none;

        &:hover {
            background-color: #f5f5f5;
            box-shadow: 0 3px 6px rgba(0,0,0,0.12);
        }
    `,
    cardName: css`
        font-size: 0.7rem;
        text-align: center;
        word-break: break-all;
        max-width: 100%;
        overflow: hidden;
        display: -webkit-box;
        -webkit-line-clamp: 2;
        -webkit-box-orient: vertical;
        color: #333;
    `,
    cardPath: css`
        font-size: 0.62rem;
        color: #aaa;
        text-align: center;
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
        max-width: 100%;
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
}


