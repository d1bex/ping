# Simple PING command from Scratch in C

## Build

1. Exec this command based on your SO

```bash
    # Linux
    gcc ping.c -o ping
``` 

```bash
    # Windows
    gcc ping.c -o ping.exe -lws2_32 -liphlpapi
```

## Run

1. Run with this command based on your SO

```bash
    # Linux
    ./ping 8.8.8.8
``` 

```bash
    # Windows
    .\ping.exe 8.8.8.8
```

## Output

- You will see this output in your terminal

```bash
./ping 8.8.8.8
Ping 8.8.8.8 with 32 bytes of data:
Answer from 8.8.8.8: bytes=32 time=26ms TTL=117
Answer from 8.8.8.8: bytes=32 time=21ms TTL=117
Answer from 8.8.8.8: bytes=32 time=23ms TTL=117
Answer from 8.8.8.8: bytes=32 time=21ms TTL=117

Ping statistics for 8.8.8.8:
Packets: sent = 4, received = 4, lost = 0
 (0% lost),
Approximate round trip times in milliseconds:
 Minimum = 21ms, Maximum = 26ms, Average = 22ms
```