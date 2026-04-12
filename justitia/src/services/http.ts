import {PSFileModel} from "@/models/file";
import {CodeOk, PLSelectResult} from "@/models/protocol";

export async function clientConsoleSelectFiles(portalUrl: string, selectQuery: Record<string, any>) {
    const selectResult: PLSelectResult<PSFileModel> = {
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
