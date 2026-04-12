import {defineConfig, loadEnv, UserConfig} from 'vite';
import react from "@vitejs/plugin-react"
import path from "path";
import {viteStaticCopy} from "vite-plugin-static-copy";
import {VitePWA} from "vite-plugin-pwa";

const isProd = process.env.NODE_ENV === 'production'

export default defineConfig((configEnv) => {
    const env = loadEnv(configEnv.mode, __dirname); // 根据 mode 来判断当前是何种环境

    console.log('defineConfig Env', env);
    return {
        mode: env.mode,
        root: process.cwd(),
        base: '/',
        publicDir: 'public',
        build: {
            sourcemap: true,    // 本就是开源项目，生产环境也生成 sourcemap 方便排查问题
            minify: 'esbuild',
            outDir: `dist`,
            emptyOutDir: false, // 不要清空输出目录，因为还有其他资源文件
            rollupOptions: {
                input: {
                    index: path.resolve(__dirname, 'index.html'),
                    // worker: path.resolve(__dirname, 'src/worker.ts'),
                },
                output: {
                    entryFileNames: `[name].js`,
                    chunkFileNames: `chunks/[name].js`,
                    assetFileNames: `assets/[name].[ext]`,
                    manualChunks(id) {
                        if (id.includes('node_modules')) {
                            return id.toString().split('node_modules/')[1].split('/')[0].toString();
                        }
                    }
                }
            },
            assetsInclude: ['**/*.wasm']
        },
        esbuild: {
            pure: isProd ? ['console.debug'] : [],
            drop: isProd ? ['debugger'] : []
        },
        plugins: [
            react(),
            viteStaticCopy({
                targets: [
                    {
                        src: 'dist/index.html',
                        dest: '.',
                        rename: '404.html'
                    }
                ]
            }),
            VitePWA({
                registerType: 'autoUpdate',
                strategies: 'injectManifest',
                srcDir: 'src',
                filename: 'worker.ts',
                devOptions: {
                    enabled: true,
                    type: 'module',
                    navigateFallback: 'index.html',
                },
            })
        ],
        resolve: {
            alias: [{
                find: "@",
                replacement: path.resolve(__dirname, "./src")
            }]
        },
        server: {
            hmr: true,
            allowedHosts: ['huable.local', 'huable.xyz', 'localhost', 'justitia.huable.local'],
            headers: {
                'Cross-Origin-Opener-Policy': 'same-origin',
                'Cross-Origin-Embedder-Policy': 'require-corp',
                'Service-Worker-Allowed': '/'
            },
        },
        clearScreen: false,
        optimizeDeps: {
           // exclude: ['@sqlite.org/sqlite-wasm'],
        },
    } as UserConfig;
});
