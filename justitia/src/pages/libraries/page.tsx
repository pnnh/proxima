import React from 'react'

import {css} from "@/gen/styled/css";
import {ConsoleLibraryFilterBar} from "./filter";
import {ConsoleLibraryMiddleBody} from "./library";
import {JAPageLayout} from "@/layout/layout";
import {useParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import {NotFoundPage} from "@/pages/notFound";

export default function JALibrariesPage() {

    let {lang} = useParams();
    if (!lang) {
        lang = getTargetLang(navigator.language, defaultLanguage)
    } else if (!isSupportedLanguage(lang)) {
        return <NotFoundPage/>
    }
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
