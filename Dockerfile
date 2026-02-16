FROM gcc:13

WORKDIR /app
COPY . .

RUN apt-get update && apt-get install -y cmake libpq-dev && rm -rf /var/lib/apt/lists/*
RUN cmake -S . -B build && cmake --build build -j4

EXPOSE 8080
CMD ["./build/ledger_service"]
