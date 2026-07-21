'use client'

import React, {useCallback, useRef, useState} from "react";
import Button from "@mui/material/Button";
import IconButton from "@mui/material/IconButton";
import Tooltip from "@mui/material/Tooltip";
import Divider from "@mui/material/Divider";
import Popover from "@mui/material/Popover";
import CircularProgress from "@mui/material/CircularProgress";
import SearchIcon from "@mui/icons-material/Search";
import ArrowBackIcon from "@mui/icons-material/ArrowBack";
import ArrowUpwardIcon from "@mui/icons-material/ArrowUpward";
import FolderOpenIcon from "@mui/icons-material/FolderOpen";
import FolderIcon from "@mui/icons-material/Folder";
import InsertDriveFileIcon from "@mui/icons-material/InsertDriveFile";
import OpenInNewIcon from "@mui/icons-material/OpenInNew";
import {clientOpenDirectory, IDirectoryEntry} from "@/services/service";
import {searchService, ISearchResult} from "@/services/search";
import {css} from "@/gen/styled/css";
import {useNavigate} from "react-router";

export function ConsoleDirectoryFilterBar({lang, keyword, canGoBack, canGoUp, onGoBack, onGoUp, onDirectoryOpened, onNavigateToDir}: {
    lang: string,
    keyword: string,
    canGoBack?: boolean,
    canGoUp?: boolean,
    onGoBack?: () => void,
    onGoUp?: () => void,
    onDirectoryOpened?: (entry: IDirectoryEntry) => void,
    onNavigateToDir?: (dirKey: string) => void,
}) {
    const navigate = useNavigate();
    const [searchText, setSearchText] = useState(keyword || '');
    const [searchResults, setSearchResults] = useState<ISearchResult[]>([]);
    const [totalCount, setTotalCount] = useState(0);
    const [searching, setSearching] = useState(false);
    const [popoverOpen, setPopoverOpen] = useState(false);
    const searchBoxRef = useRef<HTMLDivElement>(null);
    const debounceRef = useRef<ReturnType<typeof setTimeout> | null>(null);

    const runSearch = useCallback(async (query: string) => {
        if (!query.trim()) {
            setSearchResults([]);
            setTotalCount(0);
            setPopoverOpen(false);
            return;
        }
        setSearching(true);
        try {
            // Fetch 33 to detect if there are more than 32
            const results = await searchService.searchFiles(query, 33);
            setTotalCount(results.length);
            setSearchResults(results.slice(0, 32));
            setPopoverOpen(true);
        } catch (err) {
            console.error('Search failed:', err);
        } finally {
            setSearching(false);
        }
    }, []);

    const handleSearchChange = (value: string) => {
        setSearchText(value);
        if (debounceRef.current) clearTimeout(debounceRef.current);
        debounceRef.current = setTimeout(() => runSearch(value), 280);
    };

    const handleResultClick = (result: ISearchResult) => {
        setPopoverOpen(false);
        setSearchText('');
        setSearchResults([]);
        setTotalCount(0);
        onNavigateToDir?.(result.dir_key);
    };

    const handleViewAll = () => {
        setPopoverOpen(false);
        navigate(`/${lang}/search?q=${encodeURIComponent(searchText)}`);
    };

    const goOpenDirectory = () => {
        clientOpenDirectory().then(entry => {
            onDirectoryOpened?.(entry);
        }).catch(error => {
            if ((error as any)?.name === 'AbortError') return;
            console.error('open directory error', error);
        });
    };

    /** Strip "dir-" prefix and convert "/" to " › " for readable display */
    const formatPath = (path: string) =>
        path.replace(/^dir-/, '').replace(/\//g, ' › ');

    return <div className={filterStyles.middleTop}>
        <div className={filterStyles.topLeft}>
            {/* Open directory */}
            <Button size={'small'} variant={'contained'} onClick={goOpenDirectory}
                    startIcon={<FolderOpenIcon fontSize="small"/>}>
                打开目录
            </Button>

            <Divider orientation="vertical" flexItem sx={{mx: 0.5, my: 0.5}}/>

            {/* Back / Up navigation */}
            <Tooltip title="返回" arrow>
                <span>
                    <IconButton size="small" disabled={!canGoBack} onClick={onGoBack}
                                sx={{color: canGoBack ? 'var(--text-color, #333)' : undefined}}>
                        <ArrowBackIcon fontSize="small"/>
                    </IconButton>
                </span>
            </Tooltip>
            <Tooltip title="上级目录" arrow>
                <span>
                    <IconButton size="small" disabled={!canGoUp} onClick={onGoUp}
                                sx={{color: canGoUp ? 'var(--text-color, #333)' : undefined}}>
                        <ArrowUpwardIcon fontSize="small"/>
                    </IconButton>
                </span>
            </Tooltip>
        </div>

        <div className={filterStyles.topRight}>
            {/* Search box */}
            <div ref={searchBoxRef} className={filterStyles.searchBox}>
                <input
                    placeholder="搜索文件..."
                    maxLength={128}
                    value={searchText}
                    onChange={(e) => handleSearchChange(e.target.value)}
                    onKeyDown={(e) => {
                        if (e.key === 'Escape') {
                            setPopoverOpen(false);
                            setSearchText('');
                        }
                        if (e.key === 'Enter' && searchText.trim()) runSearch(searchText);
                    }}
                    onFocus={() => {
                        if (searchResults.length > 0) setPopoverOpen(true);
                    }}
                />
                {searching
                    ? <CircularProgress size={13} sx={{flexShrink: 0, color: '#1976d2'}}/>
                    : <SearchIcon fontSize={'small'} sx={{flexShrink: 0, color: '#c0c0c0'}}/>
                }
            </div>

            {/* Results dropdown — rendered in a Portal so overflow:hidden parents don't clip it */}
            <Popover
                open={popoverOpen}
                anchorEl={searchBoxRef.current}
                onClose={() => setPopoverOpen(false)}
                anchorOrigin={{vertical: 'bottom', horizontal: 'right'}}
                transformOrigin={{vertical: 'top', horizontal: 'right'}}
                disableAutoFocus
                disableEnforceFocus
                sx={{mt: '4px'}}
                slotProps={{
                    paper: {
                        sx: {
                            width: 380,
                            maxHeight: 420,
                            overflowY: 'auto',
                            borderRadius: '10px',
                            boxShadow: '0 6px 24px rgba(0,0,0,0.13)',
                        }
                    }
                }}
            >
                {searchResults.length === 0
                    ? <div className={filterStyles.searchEmpty}>
                        <SearchIcon sx={{fontSize: '1.1rem', color: '#ddd', mr: '6px'}}/>
                        无匹配结果
                    </div>
                    : <>
                        {searchResults.map((result, i) => (
                            <div
                                key={i}
                                className={filterStyles.resultItem}
                                onClick={() => handleResultClick(result)}
                            >
                                <span className={filterStyles.resultIcon}>
                                    {result.kind === 'directory'
                                        ? <FolderIcon sx={{fontSize: '1.15rem', color: '#f0c040'}}/>
                                        : <InsertDriveFileIcon sx={{fontSize: '1.15rem', color: '#90a4ae'}}/>
                                    }
                                </span>
                                <span className={filterStyles.resultInfo}>
                                    <span className={filterStyles.resultName}>{result.name}</span>
                                    <span className={filterStyles.resultPath}>{formatPath(result.path)}</span>
                                </span>
                            </div>
                        ))}
                        {totalCount > 32 && (
                            <div className={filterStyles.viewAllBar} onClick={handleViewAll}>
                                <OpenInNewIcon sx={{fontSize: '0.8rem', mr: '5px'}}/>
                                查看全部搜索结果
                            </div>
                        )}
                    </>
                }
            </Popover>
        </div>
    </div>;
}

const filterStyles = {
    middleTop: css`
        border-bottom: solid 1px #e1e1e280;
        width: 100%;
        box-sizing: border-box;
        display: flex;
        flex-direction: row;
        justify-content: space-between;
        align-items: center;
        padding: 0 0.5rem;
        font-size: 0.8rem;
        background-color: var(--background-color);
        height: 3rem;
    `,
    topLeft: css`
        display: flex;
        flex-direction: row;
        align-items: center;
        gap: 0.25rem;
    `,
    topRight: css`
        display: flex;
        flex-direction: row;
        align-items: center;
        gap: 0.5rem;
    `,
    searchBox: css`
        border: solid 1px #e0e0e0;
        border-radius: 20px;
        height: 28px;
        width: 220px;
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
    searchEmpty: css`
        display: flex;
        align-items: center;
        justify-content: center;
        padding: 1.5rem 1rem;
        color: #bbb;
        font-size: 0.8rem;
    `,
    resultItem: css`
        display: flex;
        align-items: center;
        gap: 0.6rem;
        padding: 0.55rem 0.85rem;
        cursor: pointer;
        transition: background-color 0.12s;

        &:not(:last-child) {
            border-bottom: solid 1px #f5f5f5;
        }

        &:hover {
            background-color: #f0f5ff;
        }
    `,
    resultIcon: css`
        flex-shrink: 0;
        display: flex;
        align-items: center;
    `,
    resultInfo: css`
        display: flex;
        flex-direction: column;
        min-width: 0;
        gap: 1px;
    `,
    resultName: css`
        font-size: 0.82rem;
        font-weight: 500;
        color: #1a1a1a;
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
    `,
    resultPath: css`
        font-size: 0.68rem;
        color: #aaa;
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
    `,
    viewAllBar: css`
        display: flex;
        align-items: center;
        justify-content: center;
        padding: 0.55rem 0.85rem;
        font-size: 0.75rem;
        color: var(--primary-color, #1976d2);
        border-top: solid 1px #f0f0f0;
        cursor: pointer;
        font-weight: 500;

        &:hover {
            background-color: #f0f5ff;
        }
    `,
}
