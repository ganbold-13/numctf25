FROM node:20-alpine

WORKDIR /app


RUN npx create-next-app@16.0.0 my-app --yes
RUN echo "NUMCTF{SSRF_R3aCT2Sh3ll_m4st3r_2025}" > /flag.txt

WORKDIR /app/my-app
RUN npm run build

CMD ["npm", "start"]


