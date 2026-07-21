/**
 * SQLite Web Worker — maintains an in-memory file index with FTS5 for search.
 * In-memory mode is chosen deliberately: no OPFS/COOP-COEP headers needed, and
 * the index is rebuilt incrementally as the user browses, so persistence is not critical.
 */
import sqlite3InitModule from "@sqlite.org/sqlite-wasm";

let db: any = null;

const post = (data: object) => (self as any).postMessage(data);

// Extension sets for type-based filtering (mirrors src/utils/file.ts)
const TEXT_EXTS_ARRAY = [
    '.txt', '.md', '.markdown', '.json', '.ts', '.tsx', '.js', '.jsx', '.mjs', '.cjs',
    '.css', '.scss', '.sass', '.less', '.html', '.htm', '.xml', '.yaml', '.yml',
    '.csv', '.log', '.py', '.sh', '.bash', '.zsh', '.fish', '.env', '.toml',
    '.ini', '.cfg', '.conf', '.gitignore', '.gitattributes', '.editorconfig',
    '.eslintrc', '.prettierrc', '.babelrc', '.rs', '.go', '.java', '.kt',
    '.swift', '.c', '.cpp', '.h', '.hpp', '.cs', '.php', '.rb', '.lua',
    '.r', '.sql', '.graphql', '.gql', '.vue', '.svelte', '.lock',
];
const IMAGE_EXTS_ARRAY = ['.png', '.jpg', '.jpeg', '.gif', '.svg', '.webp', '.bmp', '.tiff', '.ico'];
const TEXT_EXTS_SQL = TEXT_EXTS_ARRAY.map(e => `'${e}'`).join(',');
const IMAGE_EXTS_SQL = IMAGE_EXTS_ARRAY.map(e => `'${e}'`).join(',');

async function initDatabase(sqlite3: any) {
    const database = new sqlite3.oo1.DB(':memory:', 'c');
    database.exec(`
        CREATE TABLE IF NOT EXISTS files (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            dir_key TEXT    NOT NULL,
            name    TEXT    NOT NULL,
            path    TEXT    NOT NULL,
            kind    TEXT    NOT NULL CHECK (kind IN ('file', 'directory')),
            ext     TEXT    NOT NULL DEFAULT '',
            size    INTEGER NOT NULL DEFAULT 0
        );
        CREATE INDEX IF NOT EXISTS idx_files_dir  ON files (dir_key);
        CREATE INDEX IF NOT EXISTS idx_files_name ON files (name COLLATE NOCASE);
        CREATE INDEX IF NOT EXISTS idx_files_size ON files (size);

        -- External-content FTS5 table (content stored in 'files', not here)
        CREATE VIRTUAL TABLE IF NOT EXISTS files_fts USING fts5(
            name,
            path,
            content='files',
            content_rowid='id',
            tokenize='unicode61 remove_diacritics 1'
        );

        -- Triggers keep FTS index in sync
        CREATE TRIGGER IF NOT EXISTS files_ai AFTER INSERT ON files BEGIN
            INSERT INTO files_fts(rowid, name, path) VALUES (new.id, new.name, new.path);
        END;
        CREATE TRIGGER IF NOT EXISTS files_ad AFTER DELETE ON files BEGIN
            INSERT INTO files_fts(files_fts, rowid, name, path)
            VALUES ('delete', old.id, old.name, old.path);
        END;
        CREATE TRIGGER IF NOT EXISTS files_au AFTER UPDATE ON files BEGIN
            INSERT INTO files_fts(files_fts, rowid, name, path)
            VALUES ('delete', old.id, old.name, old.path);
            INSERT INTO files_fts(rowid, name, path) VALUES (new.id, new.name, new.path);
        END;
    `);
    return database;
}

self.onmessage = async (event) => {
    const {action, requestId, data} = event.data;

    // ── SQLITE_INIT ──────────────────────────────────────────────────────────
    if (action === 'SQLITE_INIT') {
        try {
            const sqlite3 = await sqlite3InitModule({print: () => {}, printErr: console.error});
            db = await initDatabase(sqlite3);
            post({action: 'SQLITE_READY', requestId, success: true, version: sqlite3.version.libVersion});
        } catch (err) {
            post({action: 'SQLITE_READY', requestId, success: false, error: String(err)});
        }
        return;
    }

    // ── SQLITE_INDEX ─────────────────────────────────────────────────────────
    if (action === 'SQLITE_INDEX') {
        if (!db) {
            post({action: 'SQLITE_INDEX_DONE', requestId, success: false, error: 'DB not ready'});
            return;
        }
        const {dirKey, files} = data as {
            dirKey: string;
            files: {name: string; path: string; kind: string; ext: string}[];
        };
        try {
            // Replace index for this dir_key atomically
            db.exec('BEGIN');
            db.exec({sql: 'DELETE FROM files WHERE dir_key = ?', bind: [dirKey]});
            if (files.length > 0) {
                const stmt = db.prepare(
                    'INSERT INTO files (dir_key, name, path, kind, ext) VALUES (?, ?, ?, ?, ?)'
                );
                for (const f of files) {
                    stmt.bind([dirKey, f.name, f.path, f.kind, f.ext]).stepReset();
                }
                stmt.finalize();
            }
            db.exec('COMMIT');
            post({action: 'SQLITE_INDEX_DONE', requestId, success: true, count: files.length});
        } catch (err) {
            try { db.exec('ROLLBACK'); } catch { /* ignore */ }
            post({action: 'SQLITE_INDEX_DONE', requestId, success: false, error: String(err)});
        }
        return;
    }

    // ── SQLITE_SEARCH ────────────────────────────────────────────────────────
    if (action === 'SQLITE_SEARCH') {
        if (!db) {
            post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: []});
            return;
        }
        const {query, limit = 50} = data as {query: string; limit?: number};
        const q = query.trim();
        if (!q) {
            post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: []});
            return;
        }
        const rows: any[] = [];
        try {
            // FTS5 prefix search — best for partial word / filename matching
            db.exec({
                sql: `SELECT f.id, f.dir_key, f.name, f.path, f.kind, f.ext, f.size
                      FROM files_fts fts
                      JOIN files f ON f.id = fts.rowid
                      WHERE files_fts MATCH ?
                      ORDER BY rank
                      LIMIT ?`,
                bind: [q + '*', limit],
                rowMode: 'object',
                resultRows: rows,
            });
        } catch {
            // Malformed FTS query (e.g. special chars) → fall back to LIKE
            try {
                db.exec({
                    sql: `SELECT id, dir_key, name, path, kind, ext, size
                          FROM files WHERE name LIKE ? LIMIT ?`,
                    bind: [`%${q}%`, limit],
                    rowMode: 'object',
                    resultRows: rows,
                });
            } catch { /* ignore */ }
        }
        post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: rows});
        return;
    }

    // ── SQLITE_UPDATE_SIZES ──────────────────────────────────────────────────
    if (action === 'SQLITE_UPDATE_SIZES') {
        if (!db) {
            post({action: 'SQLITE_UPDATE_SIZES_DONE', requestId, success: false, error: 'DB not ready'});
            return;
        }
        const {sizes} = data as {sizes: {path: string; size: number}[]};
        try {
            db.exec('BEGIN');
            const stmt = db.prepare('UPDATE files SET size = ? WHERE path = ?');
            for (const s of sizes) {
                stmt.bind([s.size, s.path]).stepReset();
            }
            stmt.finalize();
            db.exec('COMMIT');
            post({action: 'SQLITE_UPDATE_SIZES_DONE', requestId, success: true});
        } catch (err) {
            try { db.exec('ROLLBACK'); } catch { /* ignore */ }
            post({action: 'SQLITE_UPDATE_SIZES_DONE', requestId, success: false, error: String(err)});
        }
        return;
    }

    // ── SQLITE_SEARCH_FILTERED ───────────────────────────────────────────────
    if (action === 'SQLITE_SEARCH_FILTERED') {
        if (!db) {
            post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: []});
            return;
        }
        const {query, limit = 257, dirKeys, types, sizes} = data as {
            query: string;
            limit?: number;
            dirKeys?: string[];
            types?: string[];
            sizes?: string[];
        };
        const q = query.trim();
        if (!q) {
            post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: []});
            return;
        }

        // Build additional WHERE conditions (beyond the FTS MATCH)
        const extraConds: string[] = [];
        const extraBind: any[] = [];

        // Directory filter (parameterized to avoid injection)
        if (dirKeys && dirKeys.length > 0) {
            const placeholders = dirKeys.map(() => '?').join(',');
            extraConds.push(`f.dir_key IN (${placeholders})`);
            extraBind.push(...dirKeys);
        }

        // Type filter (ext values come from code constants — safe to embed)
        if (types && types.length > 0) {
            const typeConds: string[] = [];
            if (types.includes('text'))  typeConds.push(`(f.kind='file' AND f.ext IN (${TEXT_EXTS_SQL}))`);
            if (types.includes('image')) typeConds.push(`(f.kind='file' AND f.ext IN (${IMAGE_EXTS_SQL}))`);
            if (types.includes('other')) typeConds.push(
                `(f.kind='directory' OR (f.kind='file' AND f.ext NOT IN (${TEXT_EXTS_SQL}) AND f.ext NOT IN (${IMAGE_EXTS_SQL})))`
            );
            if (typeConds.length > 0) extraConds.push(`(${typeConds.join(' OR ')})`);
        }

        // Size filter (size=0 means unknown, treated as small)
        if (sizes && sizes.length > 0) {
            const sizeConds: string[] = [];
            if (sizes.includes('small'))  sizeConds.push('f.size < 102400');
            if (sizes.includes('medium')) sizeConds.push('(f.size >= 102400 AND f.size < 10485760)');
            if (sizes.includes('large'))  sizeConds.push('f.size >= 10485760');
            if (sizeConds.length > 0) extraConds.push(`(${sizeConds.join(' OR ')})`);
        }

        const extraWhere = extraConds.length > 0 ? `AND ${extraConds.join(' AND ')}` : '';
        const rows: any[] = [];
        try {
            db.exec({
                sql: `SELECT f.id, f.dir_key, f.name, f.path, f.kind, f.ext, f.size
                      FROM files_fts fts
                      JOIN files f ON f.id = fts.rowid
                      WHERE files_fts MATCH ?
                      ${extraWhere}
                      ORDER BY rank
                      LIMIT ?`,
                bind: [q + '*', ...extraBind, limit],
                rowMode: 'object',
                resultRows: rows,
            });
        } catch {
            // Fallback: LIKE search with dir filter only (type/size in JS post-processing)
            try {
                const fallbackBind: any[] = [`%${q}%`];
                const fallbackConds: string[] = [];
                if (dirKeys && dirKeys.length > 0) {
                    const ph = dirKeys.map(() => '?').join(',');
                    fallbackConds.push(`dir_key IN (${ph})`);
                    fallbackBind.push(...dirKeys);
                }
                fallbackBind.push(limit);
                const fallbackWhere = fallbackConds.length > 0 ? `AND ${fallbackConds.join(' AND ')}` : '';
                db.exec({
                    sql: `SELECT id, dir_key, name, path, kind, ext, size
                          FROM files WHERE name LIKE ? ${fallbackWhere} LIMIT ?`,
                    bind: fallbackBind,
                    rowMode: 'object',
                    resultRows: rows,
                });
            } catch { /* ignore */ }
        }
        post({action: 'SQLITE_SEARCH_RESULT', requestId, success: true, results: rows});
        return;
    }

    // ── SQLITE_CLEAR ─────────────────────────────────────────────────────────
    if (action === 'SQLITE_CLEAR') {
        if (!db) return;
        const {dirKey} = data as {dirKey: string};
        db.exec({sql: 'DELETE FROM files WHERE dir_key = ?', bind: [dirKey]});
        post({action: 'SQLITE_CLEAR_DONE', requestId, success: true});
    }
};
