#!/bin/bash
# Full automation for Chat Application (Server + Clients)

PORT=5000

echo "📦 Compiling server and client..."
gcc server.c -o server
gcc client.c -o client
echo "✅ Compilation done."

echo "🚀 Starting server on port $PORT..."
xterm -hold -e "./server $PORT" &

sleep 1  # wait so server starts

echo "💬 Starting client 'anas'..."
xterm -hold -e "./client 127.0.0.1 $PORT anas" &

echo "💬 Starting client 'sara'..."
xterm -hold -e "./client 127.0.0.1 $PORT sara" &

