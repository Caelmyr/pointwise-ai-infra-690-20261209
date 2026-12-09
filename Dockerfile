FROM gcc:12 AS build
WORKDIR /work
COPY Makefile main.c ./
COPY core ./core
RUN make

FROM debian:bookworm-slim
COPY --from=build /work/rollrelay /usr/local/bin/rollrelay
WORKDIR /work
ENTRYPOINT ["rollrelay"]
