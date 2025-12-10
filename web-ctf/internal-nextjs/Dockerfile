FROM node:20-alpine

WORKDIR /app


RUN npx create-next-app@16.0.0 my-app --yes
RUN echo "FLAG{fakeflag}" > /flag.txt

WORKDIR /app/my-app
RUN npm run build

CMD ["npm", "start"]


