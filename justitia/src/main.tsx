import {StrictMode} from 'react'
import {createRoot} from 'react-dom/client'
import {createBrowserRouter, RouterProvider} from "react-router";
import {NotFoundPage} from "@/pages/notFound";
import JAHomePage from "@/pages/home/home";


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
        path: '*',
        Component: NotFoundPage,
    }
]);

const root = document.getElementById('root')

createRoot(root!).render(
    <StrictMode>
        <RouterProvider router={router}/>
    </StrictMode>
)
