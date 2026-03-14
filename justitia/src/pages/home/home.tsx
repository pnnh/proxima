import {useEffect, useState} from 'react'
import React from 'react'
import {ToolsLayout} from "@/layout/layout";
import {useParams} from "react-router";
import {defaultLanguage, getTargetLang, isSupportedLanguage} from "@/locales/language";
import { NotFoundPage } from "../notFound";
import { transKey } from "@/locales/normal";

export default function JAHomePage() {
    let { lang } = useParams();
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
    return <ToolsLayout lang={lang}>
        <div className="page-container">
            home page
        </div>
    </ToolsLayout>
}
