# red-ish
Redis from scratch in C

# Build Instructions 

## Create + configure the build directory
```cmd
cmake -S . -B build
```

## Build
```cmd
cmake --build build
```

## For Testing 
```cmd
printf '*2\r\n$4\r\nECHO\r\n$3\r\nhey\r\n' | nc localhost 6379
printf '*1\r\n$4\r\nPING\r\n' | nc localhost 6379
```
