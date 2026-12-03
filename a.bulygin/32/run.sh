#!/bin/bash

GREEN='\033[0;32m'
NC='\033[0m'

pkill server32 2>/dev/null
rm -f /tmp/uds_socket_32

run_test() {
    local mode=$1
    local desc=$2
    echo -e "\n${GREEN}=== ТЕСТ: $desc ===${NC}"
    
    ./server32 $mode > server_out.txt 2>&1 &
    SERVER_PID=$!
    
    local count=0
    while [ ! -S /tmp/uds_socket_32 ]; do
        sleep 0.1
        count=$((count+1))
        if [ $count -gt 50 ]; then
            echo "Ошибка: Сервер не создал сокет!"
            kill -9 $SERVER_PID 2>/dev/null
            return
        fi
    done

    # Первый клиент шлет 20 букв A, второй - 20 букв B
    ./client32 "A" 20 &
    ./client32 "B" 20 &
    
    # Ждем, пока клиенты закончат отправку (20 * 20мс = макс 0.4 сек, но с запасом)
    sleep 1.5

    kill -SIGTERM $SERVER_PID 2>/dev/null
    wait $SERVER_PID 2>/dev/null

    echo "Результат (вся строка):"
    cat server_out.txt
}

run_test "sync" "Синхронный режим (select)"
run_test "async" "Асинхронный режим (SIGIO)"

echo -e "\n${GREEN}Все тесты завершены!${NC}"