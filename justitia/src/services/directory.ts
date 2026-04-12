import {CodeOk, PLSelectResult} from "@/models/protocol";

export interface PSDirectoryModel {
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

export async function clientConsoleSelectDirectories(portalUrl: string, selectQuery: Record<string, any>) {
    const selectResult: PLSelectResult<PSDirectoryModel> = {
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

