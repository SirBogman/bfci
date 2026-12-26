FROM debian:bookworm-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential binutils \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY Makefile bfci.c ./
COPY src/ src/
COPY tests/ tests/

RUN make

FROM build AS test

RUN make test

FROM debian:bookworm-slim AS runtime

COPY --from=build /src/bfci /usr/local/bin/bfci

ENTRYPOINT ["bfci"]
