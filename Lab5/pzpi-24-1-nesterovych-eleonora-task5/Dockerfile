FROM node:24
WORKDIR /app
ENV NODE_ENV=production

COPY server/package.json server/package-lock.json ./
RUN npm ci --omit=dev

COPY server/settings.json ./
COPY server/src ./src

EXPOSE 3000
CMD ["node", "src/server.js"]
