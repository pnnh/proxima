import React from 'react'

import {ConsoleFileFilterBar} from "./filter";
import {ConsoleFileMiddleBody} from "./file";
import {css} from "@/gen/styled/css";
import {JAPageLayout} from "@/layout/layout";
import {useParams, useSearchParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "@/pages/notFound";

export function JAFilesPage() {
    let {lang} = useParams();
    if (!lang) {
        lang = getTargetLang(navigator.language, defaultLanguage)
    } else if (!isSupportedLanguage(lang)) {
        return <NotFoundPage/>
    }
    const [searchParams] = useSearchParams();
    const dirKey = searchParams.get('dirKey');
    if (!dirKey) {
        return <NotFoundPage/>
    }
    console.info(`Directory: ${dirKey}`);
    return <JAPageLayout lang={lang}>
        <div className={pageStyles.contentContainer}>
            <ConsoleFileFilterBar lang={lang} keyword={''}/>
            <div className={pageStyles.conMiddle}>
                <ConsoleFileMiddleBody dirKey={dirKey} lang={lang}/>
                <div className={pageStyles.middlePagination}>
                </div>
            </div>
        </div>
    </JAPageLayout>
}

const pageStyles = {
    contentContainer: css`
        display: flex;
        flex-direction: column;
        width: 100%;
    `,
    conMiddle: css`
        flex-grow: 1;
        display: flex;
        flex-direction: column;
        justify-content: flex-start;
        align-items: flex-start;
        scrollbar-width: thin;
        border-radius: 4px;
        overflow-y: auto;
        overflow-x: hidden;
    `,
    middlePagination: css`
        width: 100%;
        background: var(--background-color);
    `
}
