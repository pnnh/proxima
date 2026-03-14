import typescript from '@rollup/plugin-typescript'
import commonjs from '@rollup/plugin-commonjs';
import {nodeResolve} from '@rollup/plugin-node-resolve';
import copy from "rollup-plugin-copy";
import json from "@rollup/plugin-json";
import alias from '@rollup/plugin-alias';
import path from "path";

export default {
    input: 'src/server/server.ts',
    output: {
        file: 'dist/server.mjs',
        format: 'es',
        sourcemap: false,
        exports: 'auto' // 自动处理模块导出
    },
    external: [], // 确保不将任何依赖视为外部模块
    plugins: [
        alias({
            entries: [
                {
                    find: '@',
                    replacement: path.resolve(process.cwd(), 'src'),
                }
            ],
        }),
        nodeResolve({
            preferBuiltins: true
        }),
        typescript({
            outputToFilesystem: true,
            tsconfig: "./tsconfig.json",
            exclude: ["**/client/**"]
        }),
        commonjs(),
        json(),
        copy({
            targets: [
                {src: 'src/server/templates', dest: 'dist'}
            ]
        })
    ]
}
