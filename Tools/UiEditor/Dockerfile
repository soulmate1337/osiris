FROM node:24-slim AS build
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci --ignore-scripts
COPY index.html tsconfig.json vite.config.ts ./
COPY src/ src/
COPY scripts/ scripts/
COPY server.ts ./
RUN npm run build

FROM node:24-slim
WORKDIR /app
COPY --from=build /app/dist/ dist/
COPY public/sprites/ dist/sprites/
COPY package.json server.ts ./
COPY src/tif/ src/tif/
COPY seed/ seed/
RUN mkdir /data && chown node:node /data
USER node
ENV GAME_DIR=/data
EXPOSE 8080
CMD ["node", "server.ts"]
