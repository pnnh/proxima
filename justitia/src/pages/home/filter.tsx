'use client'

import React from "react";
import {transTodo} from "@/locales/normal";
import Button from "@mui/material/Button";
import IconButton from "@mui/material/IconButton";
import Tooltip from "@mui/material/Tooltip";
import Divider from "@mui/material/Divider";
import SearchIcon from "@mui/icons-material/Search";
import ArrowBackIcon from "@mui/icons-material/ArrowBack";
import ArrowUpwardIcon from "@mui/icons-material/ArrowUpward";
import FolderOpenIcon from "@mui/icons-material/FolderOpen";
import {clientOpenDirectory, IDirectoryEntry} from "@/services/service";
import {css} from "@/gen/styled/css";

export function ConsoleDirectoryFilterBar({lang, keyword, canGoBack, canGoUp, onGoBack, onGoUp, onDirectoryOpened}: {
    lang: string,
    keyword: string,
    canGoBack?: boolean,
    canGoUp?: boolean,
    onGoBack?: () => void,
    onGoUp?: () => void,
    onDirectoryOpened?: (entry: IDirectoryEntry) => void,
}) {
    const [searchText, setSearchText] = React.useState(keyword || '');

    const goSearch = () => {
        console.debug('go search', searchText);
    }

    const goOpenDirectory = () => {
        clientOpenDirectory().then(entry => {
            console.log('Directory opened:', entry.name);
            onDirectoryOpened?.(entry);
        }).catch(error => {
            if ((error as any)?.name === 'AbortError') return;
            console.error('open directory error', error);
        });
    }

    return <div className={filterStyles.middleTop}>
        <div className={filterStyles.topLeft}>
            {/* Open directory button */}
            <Button size={'small'} variant={'contained'} onClick={goOpenDirectory}
                    startIcon={<FolderOpenIcon fontSize="small"/>}>
                打开目录
            </Button>

            <Divider orientation="vertical" flexItem sx={{mx: 0.5, my: 0.5}}/>

            {/* Navigation buttons */}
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
            <div className={filterStyles.searchBox}>
                <input placeholder={transTodo(lang, "searchPlaceholder")} maxLength={128} value={searchText}
                       onChange={(event) => setSearchText(event.target.value)}
                       onKeyDown={(event) => {
                           if (event.key === 'Enter') goSearch();
                       }}/>
                <SearchIcon fontSize={'small'} onClick={goSearch} sx={{cursor: 'pointer', color: '#999'}}/>
            </div>
        </div>
    </div>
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
        gap: 0.5rem;
    `,
    searchBox: css`
        border: solid 1px #ccc;
        border-radius: 6px;
        height: 26px;
        width: 200px;
        display: flex;
        flex-direction: row;
        gap: 0.5rem;
        align-items: center;
        padding: 0 0.5rem;

        & input {
            border: none;
            outline: none;
            flex-grow: 1;
        }
    `
}
