import {set} from 'idb-keyval';
import {IDirectoryEntry} from "@/services/service";
import {clientConsoleSelectDirectories} from "@/services/directory";
import { precacheAndRoute } from 'workbox-precaching';
// @ts-ignore
precacheAndRoute(self.__WB_MANIFEST || []);

self.addEventListener('install', event => {
    console.log('Service worker install', event);
    const eventAny = event as any;
    eventAny.waitUntil((async () => {
        const cache = await caches.open("CACHE_NAME");
        cache.addAll(['/']);
    })());
});

self.onmessage = async (event) => {
    console.log('Received message', event.data);
    const {type, data} = event.data;

    if (type === 'WORKER_INIT') {
        event.source?.postMessage({code: 'ok', message: 'main worker ready', ready: true});
    } else if (type === 'PERIODIC_UPDATE') {
        const {portalUrl} = data;
        const selectResult = await clientConsoleSelectDirectories(portalUrl, {});
        if (selectResult?.data?.range?.length > 0) {
            selectResult.data.range.forEach((model) => {
                const entryKey = `dir-${model.name}`;
                const dirEntry: IDirectoryEntry = {
                    key: entryKey,
                    name: model.name,
                    dirHandle: null,
                    isLocal: false,
                };
                set(entryKey, dirEntry).catch((err) => {
                    console.error(`Failed to store directory entry ${entryKey}:`, err);
                });
            });
        }
        event.source?.postMessage({dbId: 'my-db', ready: true});
    }
};

self.addEventListener('fetch', (_event) => {
    // fetch interception not implemented
});
