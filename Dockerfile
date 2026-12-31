FROM alpine:3.21 AS builder
RUN apk add --no-cache build-base
WORKDIR /app
COPY Makefile ./
COPY src/ src/
RUN make

FROM alpine:3.21
COPY --from=builder /app/khex /usr/local/bin/khex
ENTRYPOINT ["khex"]
