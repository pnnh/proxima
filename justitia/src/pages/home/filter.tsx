'use client'

import React from "react";
import {transTodo} from "@/locales/normal";
import Button from "@mui/material/Button";
import SearchIcon from "@mui/icons-material/Search";
import {clientOpenDirectory, IDirectoryEntry} from "@/services/service";
import {css} from "@/gen/styled/css";

export function ConsoleDirectoryFilterBar({lang, keyword, onDirectoryOpened}: {
    lang: string,
    keyword: string,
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
            if ((error as any)?.name === 'AbortError') return; // user cancelled the picker
            console.error('open directory error', error);
        });
    }

    return <div className={filterStyles.middleTop}>
        <div className={filterStyles.topLeft}>
            <Button size={'small'} variant={'contained'} onClick={goOpenDirectory}>
                打开目录
            </Button>
        </div>
        <div className={filterStyles.topRight}>
            <div className={filterStyles.searchBox}>
                <input placeholder={transTodo(lang, "searchPlaceholder")} maxLength={128} value={searchText}
                       onChange={(event) => setSearchText(event.target.value)}
                       onKeyDown={(event) => {
                           if (event.key === 'Enter') goSearch();
                       }}/>
                <SearchIcon fontSize={'small'} onClick={goSearch}/>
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
        padding: 0.5rem;
        font-size: 0.8rem;
        background-color: var(--background-color);
        height: 3rem;
    `,
    topLeft: css`
        display: flex;
        flex-direction: row;
        gap: 0.5rem;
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
