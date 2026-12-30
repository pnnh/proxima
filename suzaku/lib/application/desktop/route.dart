import 'package:flutter/material.dart';
import 'package:go_router/go_router.dart';

import 'pages/files/page.dart';

final GoRouter desktopRouter = GoRouter(
  routes: <RouteBase>[
    GoRoute(
      path: '/',
      builder: (BuildContext context, GoRouterState state) {
        return const DFilesPage();
      },
    )
  ],
);
