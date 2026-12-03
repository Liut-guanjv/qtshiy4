#!/bin/bash
export PATH="/d/Qt/6.10.3/mingw_64/bin:/d/Qt/Tools/mingw1310_64/bin:$PATH"
W=C:/Users/MECHREVO/Documents/chat_lab4/build
B=/c/Users/MECHREVO/Documents/chat_lab4/build
cd "$B" || exit 1
mkdir -p shots
rm -f shots/*.png

S=./server/release/ChatServer.exe
C=./client/release/ChatClient.exe

echo "== 第一轮：三客户端在线 =="
$S --port 8899 --shot "$W/shots/2_server.png" --shot-delay 14000 &
sleep 1.5
$C --name wliu  --server 127.0.0.1:8899 --autologin --script 1 --shot "$W/shots/3_chat_wliu.png"  --shot-delay 10000 &
$C --name wliu1 --server 127.0.0.1:8899 --autologin --script 2 --shot "$W/shots/4_chat_wliu1.png" --shot-delay 10000 &
$C --name wliu2 --server 127.0.0.1:8899 --autologin --script 3 --shot "$W/shots/5_chat_wliu2.png" --shot-delay 10000 &
$C --server 127.0.0.1:8899 --shot "$W/shots/1_login.png" --shot-delay 2500 &
wait
sleep 1
echo "== 第二轮：一人退出，用户列表同步 =="
$S --port 8899 --shot "$W/shots/6_server_after_quit.png" --shot-delay 12000 &
sleep 1.2
$C --name wliu  --server 127.0.0.1:8899 --autologin --script 1 --shot "$W/shots/6_after_quit.png" --shot-delay 10500 &
timeout 6 $C --name wliu2 --server 127.0.0.1:8899 --autologin --script 3 >/dev/null 2>&1
sleep 4
wait
sleep 1
echo "== 第三轮：服务器关闭 =="
$S --port 8899 &
SRV=$!
sleep 1.5
$C --name wliu --server 127.0.0.1:8899 --autologin --shot "$W/shots/7_server_down.png" --shot-delay 8000 &
CLI=$!
sleep 4.5
kill $SRV 2>/dev/null
wait $CLI
kill $SRV 2>/dev/null
sleep 0.5
ls -la shots
