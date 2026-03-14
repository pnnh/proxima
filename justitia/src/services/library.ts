'use client'

import {CodeOk, PLSelectResult} from "@pnnh/atom";

export interface PSLibraryModel {
    name: string
    title: string
    create_time: string
    update_time: string
    creator: string
    description: string
    image: string
    profile: string
    uid: string
    lang: string
    match: string
    owner: string
    header: string
}

export async function clientConsoleSelectLibraries(portalUrl: string, selectQuery: Record<string, any>) {
    // const rawQuery = queryString.stringify(selectQuery)
    // const url = `${portalUrl}/console/personal/libraries?${rawQuery}`
    // const selectResult = await clientMakeGet<PLSelectResult<PSLibraryModel>>(url)
    //
    // if (!selectResult || selectResult.code !== CodeOk || !selectResult.data) {
    //     console.debug('获取个人库列表失败', selectResult);
    //     return undefined;
    // }
    // return selectResult.data
    const selectResult: PLSelectResult<PSLibraryModel> = {
        code: CodeOk,
        message: "Ok",
        data: {
            page: 1,
            size: 10,
            count: 0,
            range: []
        }
    }
    return selectResult
}
