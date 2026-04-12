/**
 * SearchService — promise-based wrapper around the SQLite Web Worker.
 * Import `searchService` (the singleton) and call:
 *   - `init(worker)`          once on app startup
 *   - `indexFiles(dirKey, …)` after every directory enumeration (non-blocking)
 *   - `searchFiles(query)`    from the search box input handler
 */

export interface ISearchResult {
    id: number;
    dir_key: string;
    name: string;
    path: string;
    kind: 'file' | 'directory';
    ext: string;
    size: number;
}

export interface ISearchFilters {
    /** Limit search to specific directory keys (undefined = all) */
    dirKeys?: string[];
    /** Filter by file type category (undefined = all) */
    types?: Array<'text' | 'image' | 'other'>;
    /** Filter by file size range (undefined = all) */
    sizes?: Array<'small' | 'medium' | 'large'>;
}

type Pending = {resolve: (v: any) => void; reject: (r: any) => void};

class SearchService {
    private worker: Worker | null = null;
    private _ready = false;
    private pending = new Map<string, Pending>();
    private counter = 0;

    /**
     * Attach the SQLite worker.  Call once, immediately after creating the worker.
     * Returns a promise that resolves when the DB is initialised.
     */
    init(worker: Worker): Promise<void> {
        this.worker = worker;
        worker.onmessage = (e) => this._onMessage(e.data);
        return this._send('SQLITE_INIT', undefined);
    }

    private _send<T = void>(action: string, data: unknown): Promise<T> {
        return new Promise((resolve, reject) => {
            if (!this.worker) {
                reject(new Error('SearchService: worker not initialised'));
                return;
            }
            const requestId = `${action}_${this.counter++}`;
            this.pending.set(requestId, {resolve, reject});
            this.worker.postMessage({action, requestId, data});
        });
    }

    private _onMessage(msg: any) {
        const {action, requestId, success, error, ...rest} = msg;
        if (action === 'SQLITE_READY' && success) {
            this._ready = true;
            console.log('SQLite search ready, version:', rest.version);
        }
        if (requestId && this.pending.has(requestId)) {
            const {resolve, reject} = this.pending.get(requestId)!;
            this.pending.delete(requestId);
            if (success !== false) {
                resolve(rest);
            } else {
                reject(new Error(error ?? 'Worker error'));
            }
        }
    }

    /**
     * Index all entries of a directory (replaces any previous index for that dirKey).
     * Fire-and-forget — errors are swallowed to never block the UI.
     */
    indexFiles(
        dirKey: string,
        files: {name: string; path: string; kind: string; ext: string}[]
    ): Promise<void> {
        if (!this._ready) return Promise.resolve();
        return this._send('SQLITE_INDEX', {dirKey, files});
    }

    /** Full-text search across all indexed entries. Returns [] if not ready. */
    async searchFiles(query: string, limit = 50): Promise<ISearchResult[]> {
        if (!this._ready || !query.trim()) return [];
        try {
            const res = await this._send<{results: ISearchResult[]}>('SQLITE_SEARCH', {query, limit});
            return res.results ?? [];
        } catch (err) {
            console.warn('SearchService.searchFiles error:', err);
            return [];
        }
    }

    /** Filtered full-text search with optional dir/type/size filters. Returns [] if not ready. */
    async searchFilesFiltered(query: string, filters: ISearchFilters = {}, limit = 50): Promise<ISearchResult[]> {
        if (!this._ready || !query.trim()) return [];
        try {
            const res = await this._send<{results: ISearchResult[]}>('SQLITE_SEARCH_FILTERED', {
                query,
                limit,
                dirKeys: filters.dirKeys,
                types: filters.types,
                sizes: filters.sizes,
            });
            return res.results ?? [];
        } catch (err) {
            console.warn('SearchService.searchFilesFiltered error:', err);
            return [];
        }
    }

    /** Batch-update file sizes in the index (call after reading file handles in background). */
    updateFileSizes(sizes: {path: string; size: number}[]): Promise<void> {
        if (!this._ready || sizes.length === 0) return Promise.resolve();
        return this._send('SQLITE_UPDATE_SIZES', {sizes});
    }

    /** Remove index entries for a specific dirKey (e.g. when a dir is removed). */
    clearIndex(dirKey: string): Promise<void> {
        if (!this._ready) return Promise.resolve();
        return this._send('SQLITE_CLEAR', {dirKey});
    }

    get ready() {
        return this._ready;
    }
}

export const searchService = new SearchService();

