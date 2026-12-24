FROM ubuntu:22.04

RUN apt-get update && \
apt-get install -y build-essential cmake gdb && \
apt-get clean

WORKDIR /app
COPY . /app
RUN make clean && make

# -s: tokens, -p: syntax tree, -t: type check, -r: run step by step
CMD ["./build/autolang", "examples/brake.alang", "-r", "speed=80", "brakePressed=true"]
