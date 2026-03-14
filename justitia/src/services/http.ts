'use client'

import {CodeOk, PLSelectResult} from "@pnnh/atom";
import {PSImageModel} from "@/models/image";


export async function clientConsoleSelectImages(portalUrl: string, selectQuery: Record<string, any>) {
    // const rawQuery = queryString.stringify(selectQuery)
    // const url = `${portalUrl}/console/personal/images?${rawQuery}`
    // const selectResult = await clientMakeGet<PLSelectResult<PSImageModel>>(url)
    //
    // if (!selectResult || selectResult.code !== CodeOk || !selectResult.data) {
    //     console.debug('获取图片列表失败', selectResult);
    //     return undefined;
    // }
    // return selectResult.data
    const selectResult: PLSelectResult<PSImageModel> = {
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
