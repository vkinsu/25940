
#!/bin/sh

CNT=8
ALO=500
AHI=500
BLO=400
BHI=600
MODE=""

# Режим замера производительности
if [ "$1" = "bench" ]; then
    CNT=5000
    ALO=0
    AHI=0
    BLO=0
    BHI=0
    MODE=bench
fi

PIDS=""

# При аварийном выходе завершаем запущенные нами процессы
trap 'if [ -n "$PIDS" ]; then kill $PIDS 2>/dev/null; fi' 0
trap 'exit 130' INT
trap 'exit 143' TERM

# Запускаем два сервера
./server32 async 2 $MODE &
S1=$!
PIDS="$PIDS $S1"

./server32 sync 2 $MODE &
S2=$!
PIDS="$PIDS $S2"

sleep 1

# Запускаем клиентов A
./client32 async A 10 $ALO $AHI $CNT 123 &
A1=$!
PIDS="$PIDS $A1"

./client32 sync A 10 $ALO $AHI $CNT 123 &
A2=$!
PIDS="$PIDS $A2"

if [ "$MODE" != "bench" ]; then
    sleep 1
fi

# Запускаем клиентов B
./client32 async B 20 $BLO $BHI $CNT 456 &
B1=$!
PIDS="$PIDS $B1"

./client32 sync B 20 $BLO $BHI $CNT 456 &
B2=$!
PIDS="$PIDS $B2"

# Ожидаем завершения всех процессов
wait "$A1" || exit 1
wait "$A2" || exit 1
wait "$B1" || exit 1
wait "$B2" || exit 1
wait "$S1" || exit 1
wait "$S2" || exit 1

PIDS=""
