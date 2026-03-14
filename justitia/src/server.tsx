
import express, {Request, Response, NextFunction} from "express";
import http from "http";
import cors from 'cors'
import stripAnsi from "strip-ansi";
import {engine} from "express-handlebars";
import path from 'node:path'

const workerPort = process.env.PORT || 5373;

type HandlerFunc = (request: Request, response: Response) => Promise<Response<any, Record<string, any>> | undefined | void>;

function handleErrors(handlerFunc: HandlerFunc) {

    return async (req: Request, res: Response, next: NextFunction) => {
        try {
            await handlerFunc(req, res);
        } catch (e) {
            next(e);
        }
    }
}

async function healthCheck(
    request: Request,
    response: Response,) {
    response.status(200).send({
        code: 200,
        message: 'ok'
    })
}

function runMain() {
    const server = express();

    // 解决跨域问题
    server.use(cors({
        credentials: true,
        origin: true,
    }));
    server.use(express.json());
    server.use(express.urlencoded({extended: true}));

    server.get('/ebase58/healthz', handleErrors(healthCheck));

    server.engine('handlebars', engine());
    server.engine('.hbs', engine({extname: '.hbs'}));
    server.set('view engine', '.hbs');

    const cwd = process.cwd();
    console.log('current dir', cwd)

    const mainParams: any = {}

    console.log('isProd')

    server.set('views', path.join(cwd, 'dist', 'templates'));
    server.use('/', express.static(path.join(cwd, 'dist', 'client')));

    server.get('/{*any}', (req, res) => {
        const wantLang = req.get('accept-language') || 'en';
        mainParams.pageLang = 'en'
        res.render('home', mainParams);
    });

    server.use((err: Error, req: Request, res: Response, next: NextFunction) => {
        const message = stripAnsi(err.stack || err.message || 'Unknown error')
        res.status(500).send({
            code: 500,
            message: message
        })
    })

    const httpServer = http.createServer(server);

    httpServer.listen(workerPort, async () => {
        console.log(
            `Worker server is running on http://0.0.0.0:${workerPort}`,
        );
    });
}

runMain();
