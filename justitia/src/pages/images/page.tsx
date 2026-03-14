import React from 'react'

import {ConsoleImageFilterBar} from "./filter";
import {ConsoleImageMiddleBody} from "./image";
import {css} from "@/gen/styled/css";
import {JAPageLayout} from "@/layout/layout";
import {useParams, useSearchParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "@/pages/notFound";

export function JAImagesPage() {
    let {lang} = useParams();
    if (!lang) {
        lang = getTargetLang(navigator.language, defaultLanguage)
    } else if (!isSupportedLanguage(lang)) {
        return <NotFoundPage/>
    }
    const [searchParams] = useSearchParams();
    const libName = searchParams.get('libName');
    if (!libName) {
        return <NotFoundPage/>
    }
    console.info(`Library: ${libName}`);
    return <JAPageLayout lang={lang}>
        <div className={pageStyles.contentContainer}>
            <ConsoleImageFilterBar lang={lang} keyword={''}/>
            <div className={pageStyles.conMiddle}>
                <ConsoleImageMiddleBody libKey={libName} lang={lang}/>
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
