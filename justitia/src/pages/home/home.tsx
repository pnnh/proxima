import React, {useEffect} from 'react'
import {JAPageLayout} from "@/layout/layout";
import {useParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "../notFound";
import {transKey} from "@/locales/normal";
import {css} from "@/gen/styled/css";
import {ConsoleLibraryMiddleBody} from "@/pages/home/library";
import {ConsoleLibraryFilterBar} from "@/pages/home/filter";

export default function JAHomePage() {
    let {lang} = useParams();
    if (!lang) {
        lang = getTargetLang(navigator.language, defaultLanguage)
    } else if (!isSupportedLanguage(lang)) {
        return <NotFoundPage/>
    }
    useEffect(() => {
        document.documentElement.lang = lang
        document.title = transKey(lang, 'ProductTitle')
        const descEl = document.querySelector('meta[name="description"]')
        if (descEl) {
            descEl.setAttribute('content', transKey(lang, 'ToolDesc'));
        }
    }, [lang]);
    return <JAPageLayout lang={lang}>
        <div className={pageStyles.consolePage}>
            <div className={pageStyles.libGrid}>
                <div className={pageStyles.libHeader}>
                    <ConsoleLibraryFilterBar lang={lang} keyword={''}/>
                </div>
                <ConsoleLibraryMiddleBody lang={lang}/>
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
