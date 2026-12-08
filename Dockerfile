FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN make race2fix race2fix_tsan race2fix_bridge

ENV PORT=10000

EXPOSE 10000

CMD ["./race2fix_bridge"]
