import React, {useCallback, useEffect, useState} from 'react'
import {JAPageLayout} from "@/layout/layout";
import {useParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "../notFound";
import {transKey} from "@/locales/normal";
import {css} from "@/gen/styled/css";
import {ConsoleDirectoryMiddleBody} from "@/pages/home/library";
import {ConsoleDirectoryFilterBar} from "@/pages/home/filter";
import {
    clientEnumerateDirectory,
    clientLoadDirectoryEntries,
    clientVerifyFilePermission,
    IDirectoryEntry,
    IFSEntry,
} from "@/services/service";

export default function JAHomePage() {
    const {lang: rawLang} = useParams();
    const lang = rawLang ? rawLang : getTargetLang(navigator.language, defaultLanguage);

    const [rootDirEntry, setRootDirEntry] = useState<IDirectoryEntry | null>(null);
    const [subdirs, setSubdirs] = useState<IFSEntry[]>([]);
    const [permissionNeeded, setPermissionNeeded] = useState(false);

    const loadSubdirs = useCallback(async (entry: IDirectoryEntry) => {
        const all = await clientEnumerateDirectory(entry.dirHandle);
        setSubdirs(all.filter(e => e.kind === 'directory'));
        setPermissionNeeded(false);
    }, []);

    useEffect(() => {
        if (!isSupportedLanguage(lang)) return;
        document.documentElement.lang = lang;
        document.title = transKey(lang, 'ProductTitle');
        const descEl = document.querySelector('meta[name="description"]');
        if (descEl) descEl.setAttribute('content', transKey(lang, 'ToolDesc'));

        // Try to restore the last opened root directory
        clientLoadDirectoryEntries().then(async (dirEntries) => {
            if (dirEntries.length === 0) return;
            const last = dirEntries[dirEntries.length - 1];
            setRootDirEntry(last);
            const hasPermission = await clientVerifyFilePermission(last);
            if (hasPermission) {
                await loadSubdirs(last);
            } else {
                setPermissionNeeded(true);
            }
        }).catch(() => {/* no saved dirs — that's fine */});
    }, [lang, loadSubdirs]);

    const handleDirectoryOpened = useCallback(async (entry: IDirectoryEntry) => {
        setRootDirEntry(entry);
        try {
            await loadSubdirs(entry);
        } catch (err) {
            console.error('Failed to enumerate directory', err);
        }
    }, [loadSubdirs]);

    if (!isSupportedLanguage(lang) && rawLang !== undefined) {
        return <NotFoundPage/>;
    }

    return <JAPageLayout lang={lang}>
        <div className={pageStyles.consolePage}>
            <div className={pageStyles.libGrid}>
                <div className={pageStyles.libHeader}>
                    <ConsoleDirectoryFilterBar
                        lang={lang}
                        keyword={''}
                        onDirectoryOpened={handleDirectoryOpened}
                    />
                </div>
                <ConsoleDirectoryMiddleBody
                    lang={lang}
                    subdirs={subdirs}
                    rootDirEntry={rootDirEntry}
                    permissionNeeded={permissionNeeded}
                    onPermissionGranted={loadSubdirs}
                />
            </div>
        </div>
    </JAPageLayout>
}

const pageStyles = {
    consolePage: css`
    `,
    libGrid: css`
        display: flex;
        flex-direction: column;
        gap: 1rem;
        height: 100%;
    `,
    libHeader: css`
        display: flex;
        flex-direction: row;
        gap: 1rem;
    `
}
