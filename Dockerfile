FROM debian:bookworm-slim

WORKDIR /vibes
RUN apt-get update
RUN apt-get install cmake libfftw3-dev libgtk-3-0 libgtk-3-dev jackd2 libjack-jackd2-dev -y

COPY . .

#RUN cmake -B./cmake-build-debug && cmake --build cmake-build-debug
RUN make vibes

CMD ["./vibes"]
