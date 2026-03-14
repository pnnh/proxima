FROM node:22 AS base

FROM base AS deps

ARG DEBIAN_FRONTEND=noninteractive

WORKDIR /app
COPY package.json package-lock.json ./

RUN npm install

FROM deps AS builder
WORKDIR /app
COPY --from=deps /app/node_modules ./node_modules
COPY . .
RUN npm run build
RUN npm run rollup

FROM base AS runner
WORKDIR /app

RUN addgroup --system --gid 1001 nodejs
RUN adduser --system --uid 1001 ebase58 --ingroup nodejs

RUN chown -R ebase58:nodejs /app
COPY --from=builder --chown=ebase58:nodejs /app/dist ./dist

USER ebase58

ENV PORT=5373
ENV HOSTNAME="0.0.0.0"

CMD ["node", "dist/server.mjs"]