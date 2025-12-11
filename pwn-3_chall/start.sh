#!/bin/bash

# Start FastAPI backend in background
echo "🚀 Starting FastAPI backend..."
uvicorn main:app --host 127.0.0.1 --port 8000 &

# Wait a moment for FastAPI to start
sleep 2

# Start nginx in foreground
echo "🌐 Starting nginx frontend server..."
nginx -g "daemon off;"
