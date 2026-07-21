import React from 'react'
import styles from './layout.module.css'
import {ContentPublicNavbar} from "@/layout/navbar";
import {GlobalLayout} from "@/layout/global";

export function JAPageLayout({
                                 lang,
                                 children,
                             }: {
    lang: string,
    children: React.ReactNode,
}) {
    return <GlobalLayout>
        <div className={styles.templateContainer}>
            <div className={styles.templateNavbar}>
                <ContentPublicNavbar lang={lang}/>
            </div>
            <div className={styles.templateBody}>
                <div className={styles.bodyContainer}>
                    {children}
                </div>
            </div>
        </div>
    </GlobalLayout>
}
