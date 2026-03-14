import styles from './navbar.module.css'
import {PSLanguageSelector} from "@/layout/language";
import {ThemeSwitch} from "@/layout/theme";
import {transTodo} from "@/locales/normal";
import React from 'react';
import {css} from "@/gen/styled/css";

export function ContentPublicNavbar({lang}: { lang: string }) {
    const isLinkActive = (toolKey: string) => {
        const currentPath = window.location.pathname;
        if (currentPath.indexOf(toolKey) !== -1) {
            return true;
        }
        return toolKey === 'password' && currentPath.length <= 5;   // 首页以及/zh之类语言页面也算密码工具的入口，此时pathname比较短
    }
    return <div className={styles.navHeader}>
        <div className={styles.leftNav}>
            <a className={styles.brandLink} href={`/`}>
                <img src='/logo48.png' alt='logo'/>
            </a>
        </div>
        <div>
            <a className={navStyles.toolLink} style={isLinkActive('home') ? {color: 'var(--primary-color)'} : {}}
               href={`/${lang}`}>
                {transTodo(lang, "文件")}</a>
        </div>
        <div className={styles.rightNav}>
            <ThemeSwitch lang={lang}/>
            <PSLanguageSelector lang={lang}/>
        </div>
    </div>
}

const navStyles = {
    toolLink: css`
        text-decoration: none;
        color: var(--text-color);
        font-size: 14px;
        margin-right: 16px;
        display: inline-block;
        border-radius: 4px;
        padding: 4px 8px;
        transition: background-color 0.2s;

        &:hover {
            background-color: var(--background-color);
        }
    `
}
