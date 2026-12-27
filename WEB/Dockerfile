# The item browser as a static site: Vite builds it, nginx serves it on port 80.
# The game data (items.json, atlas.json, meta.json, icons/) comes from deploy/game-data.tar.gz, because
# `npm run extract` needs the database and the game files. See README.md, "Deployment".
FROM node:22-slim AS build
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci --ignore-scripts
COPY index.html tsconfig.json vite.config.ts ./
COPY src/ src/
COPY public/ public/
ADD deploy/game-data.tar.gz public/
RUN npm run build

FROM nginx:1.29-alpine
COPY deploy/nginx.conf /etc/nginx/conf.d/default.conf
COPY --from=build /app/dist /usr/share/nginx/html
EXPOSE 80
