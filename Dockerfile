FROM gcc:latest

WORKDIR /app
COPY . .

RUN g++ -std=c++17 backend.cpp -o server -lpthread

EXPOSE 8080

CMD ["./server"]
