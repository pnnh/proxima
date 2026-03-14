import {StrictMode} from 'react'
import {createRoot} from 'react-dom/client'
import {createBrowserRouter, RouterProvider} from "react-router";
import {NotFoundPage} from "@/pages/notFound";
import JAHomePage from "@/pages/home/home";
import {JAImagesPage} from "@/pages/images/page";

import $ from 'jquery';
import {langEnUS} from "@/locales/language";
import JALibrariesPage from "@/pages/libraries/page";

function setupPWA(lang: string) {
    const manifestLink = document.getElementById('manifest-link') as HTMLLinkElement | null;
    if (!manifestLink) {
        return
    }
    if (manifestLink.dataset.setupPWA === "true") {
        return
    }
    manifestLink.dataset.setupPWA = "true";

    const registerServiceWorker = async () => {
        if ("serviceWorker" in navigator) {
            try {
                // First, get all existing registrations
                // navigator.serviceWorker.getRegistrations().then((registrations) => {
                //     console.log(`Found ${registrations.length} Service Workers:`, registrations);
                //
                //     // Traverse and uninstall each one
                //     const unregisterPromises = registrations.map((registration) => {
                //         console.log(`Unregistering SW for scope: ${registration.scope}`);
                //         return registration.unregister();
                //     });
                //
                //     return Promise.all(unregisterPromises);
                // }).then((results) => {
                //     console.log('All unregistrations completed:', results);  // Array of true/false
                // }).catch((error) => {
                //     console.error('Failed to unregister SWs:', error);
                // });

                // Setup message handler to receive messages from the service worker
                // let msgHandler = (event: MessageEvent) => {
                //     console.log('Received message from SW:', event.data);
                //
                //     const {type, status, timestamp} = event.data;  // Parse as needed
                //
                //     if (type === 'PERIODIC_UPDATE') {
                //         console.log('Reply confirmed:', status, 'at', timestamp);
                //         // Handle the reply, e.g., update UI
                //     } else if (type === 'SQLITE_READY') {
                //         console.log('SQLite is ready in SW at', timestamp);
                //     }
                // }
                // navigator.serviceWorker.addEventListener('message', msgHandler);

                // Now register the new service worker
                // const workerUrl = '/worker.js'
                // const registration = await navigator.serviceWorker.register(workerUrl, {
                //     scope: "/",
                //     type: 'module'
                // });
                // if (registration.installing) {
                //     console.log("Installing Service worker");
                // } else if (registration.waiting) {
                //     console.log("Service worker installed");
                // } else if (registration.active) {
                //     console.log("Active Service worker");
                // }
            } catch (error) {
                console.error(`ServiceWorker register failed：${error}`);
            }
        }
    };
    // const workerInfo = getStorage('worker-info');
    // if (workerInfo) {
    //     const info = workerInfo;
    //     const now = Date.now();
    //     const duration = 3 * 24 * 3600 * 1000
    //     if (info.timestamp && now - info.timestamp < duration) {
    //         console.log('ServiceWorker recently unregistered, skip registering');
    //         return;
    //     }
    // }
    // registerServiceWorker().then(() => {
    //     console.log('ServiceWorker registered');
    //     const workerInfo = {timestamp: Date.now()};
    //     setStorage('worker-info', workerInfo);
    // }).catch(e => {
    //     console.error('ServiceWorker register error', e);
    // });
}

async function setupJAMainWorker() {
    const worker = new Worker(new URL('./services/sqlite.ts', import.meta.url), {type: 'module'});

    worker.postMessage({type: 'WORKER_INIT'});
    worker.onmessage = (e) => {
        console.log('Received message from MainWorker', e.data);
        if (e.data.success) {
            console.log('JAWORKER ready:', e.data);
        } else {
            console.error('Init failed:', e.data.error);
        }
    };
    const workerUrl = new URL('./services/worker.ts', import.meta.url)
    const registration = await navigator.serviceWorker.register(workerUrl, {
        scope: "/",
        type: 'module'
    });
    if (registration.installing) {
        console.log("Installing Service worker");
    } else if (registration.waiting) {
        console.log("Service worker installed");
    } else if (registration.active) {
        console.log("Active Service worker");
    }
}

function setupSqliteWorker() {
    const worker = new Worker(new URL('./services/sqlite.ts', import.meta.url),
        {type: 'module'});
    worker.postMessage({action: 'SQLITE_INIT'});
    worker.onmessage = (e) => {
        if (e.data.success) {
            console.log('DB ready:', e.data.isPersistent ? 'Persistent (OPFS)' : 'In-memory fallback');
        } else {
            console.error('Init failed:', e.data.error);
        }
    };
}

$(async function () {
    // 因为库中间接引用了Prism，而它有一个自动执行的全局Worker，它会接收发送给其它Worker的消息并尝试处理，导致出现错误
    // 所以需要禁止Prism自动高亮代码块，否则会导致服务端和客户端渲染结果不一致错误
    // const winAny = window as any;
    // winAny.Prism = winAny.Prism || {};
    // winAny.Prism.manual = true;
    // winAny.Prism.disableWorkerMessageHandler = true;

    const lang = document.documentElement.lang || langEnUS;
    setupPWA(lang)

    setupJAMainWorker()
    setupSqliteWorker()
})

let router = createBrowserRouter([
    {
        path: "/",
        Component: JAHomePage,
    },
    {
        path: '/:lang',
        Component: JAHomePage,
    },
    {
        path: '/libraries',
        Component: JALibrariesPage,
    },
    {
        path: '/:lang/libraries',
        Component: JALibrariesPage,
    },
    {
        path: '/images',
        Component: JAImagesPage,
    },
    {
        path: '/:lang/images',
        Component: JAImagesPage,
    },
    {
        path: '*',
        Component: NotFoundPage,
    }
]);

const root = document.getElementById('root')

if (!root) {
    throw new Error('Root Not Found');
}

createRoot(root).render(
    <StrictMode>
        <RouterProvider router={router}/>
    </StrictMode>
)
