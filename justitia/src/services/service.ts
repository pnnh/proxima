import {entries, get, set} from 'idb-keyval';

/** A root or sub-directory opened by the user, persisted in IndexedDB */
export interface IDirectoryEntry {
    key: string;        // IDB key, e.g. 'dir-Photos' or 'dir-Photos/2024'
    name: string;       // Directory display name
    dirHandle: any;     // FileSystemDirectoryHandle
    isLocal: boolean;
}

/** A child filesystem entry (file or subdirectory) enumerated from a directory */
export interface IFSEntry {
    name: string;
    kind: 'file' | 'directory';
    handle: any;        // FileSystemFileHandle | FileSystemDirectoryHandle
}

/** Open a directory picker, persist the handle to IndexedDB, return the entry */
export async function clientOpenDirectory(): Promise<IDirectoryEntry> {
    const dirHandle = await (window as any).showDirectoryPicker({mode: 'read'});
    const dirKey = `dir-${dirHandle.name}`;
    const dirEntry: IDirectoryEntry = {
        key: dirKey,
        name: dirHandle.name,
        dirHandle,
        isLocal: true,
    };
    await set(dirKey, dirEntry);
    return dirEntry;
}

/** Save (or update) any directory entry in IndexedDB (used when drilling into subdirs) */
export async function clientSaveDirectoryEntry(entry: IDirectoryEntry): Promise<void> {
    await set(entry.key, entry);
}

/** Load all saved directory entries from IndexedDB */
export async function clientLoadDirectoryEntries(): Promise<IDirectoryEntry[]> {
    const allEntries = await entries();
    return allEntries
        .filter(([key]) => key.toString().startsWith('dir-'))
        .map(([, value]) => value as IDirectoryEntry);
}

/** Load a specific directory entry from IndexedDB by key */
export async function clientGetDirectoryEntry(dirKey: string): Promise<IDirectoryEntry> {
    const entry = await get(dirKey);
    if (!entry) throw new Error(`Directory not found in IndexedDB: ${dirKey}`);
    return entry as IDirectoryEntry;
}

/** Check if read permission is already granted (without prompting the user) */
export async function clientVerifyFilePermission(
    dirEntry: IDirectoryEntry,
    mode: 'read' | 'readwrite' = 'read'
): Promise<boolean> {
    if (!dirEntry.isLocal || !dirEntry.dirHandle) return true;
    return await dirEntry.dirHandle.queryPermission({mode}) === 'granted';
}

/** Request read permission from the user if not already granted */
export async function clientRequestFilePermission(
    dirEntry: IDirectoryEntry,
    mode: 'read' | 'readwrite' = 'read'
): Promise<boolean> {
    if (!dirEntry.isLocal || !dirEntry.dirHandle) return true;
    if (await dirEntry.dirHandle.queryPermission({mode}) === 'granted') return true;
    return await dirEntry.dirHandle.requestPermission({mode}) === 'granted';
}

/**
 * Enumerate all immediate children of a directory handle.
 * Returns directories first (alphabetically), then files (alphabetically).
 */
export async function clientEnumerateDirectory(dirHandle: any): Promise<IFSEntry[]> {
    const result: IFSEntry[] = [];
    for await (const [name, handle] of dirHandle.entries()) {
        result.push({name, kind: handle.kind as 'file' | 'directory', handle});
    }
    result.sort((a, b) => {
        if (a.kind !== b.kind) return a.kind === 'directory' ? -1 : 1;
        return a.name.localeCompare(b.name);
    });
    return result;
}
