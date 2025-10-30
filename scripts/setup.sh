#!/bin/bash

echo "=========================================="
echo "  Smart Sleep Environment Monitor Setup"
echo "  Board: ESP32-S3-DevKitC"
echo "=========================================="

# Create virtual environment
echo "Creating Python virtual environment..."
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate

# Install west
echo "Installing west (Zephyr meta-tool)..."
pip install west

# Initialize Zephyr workspace
if [ ! -d "~/zephyrproject/zephyr" ]; then
    echo "Initializing Zephyr workspace..."
    west init ~/zephyrproject
    cd ~/zephyrproject
    west update
    west zephyr-export
fi

# Install Python dependencies
echo "Installing Python dependencies..."
pip install -r ~/zephyrproject/zephyr/scripts/requirements.txt
pip install esptool
pip install esp-idf-monitor

# Set up environment variables
echo "Configuring environment..."
cat >> ~/.bashrc << 'ENVEOF'

# Smart Sleep Environment Monitor - Development Environment
export ZEPHYR_BASE=~/zephyrproject/zephyr
source ~/zephyrproject/.venv/bin/activate

# ESP32-S3 Configuration
export IDF_PATH=/opt/esp-idf
export PATH="/opt/xtensa-esp32s3-elf/bin:$PATH"

# Zephyr ESP32 settings
export ESPRESSIF_TOOLCHAIN_PATH="/opt/xtensa-esp32s3-elf"
export ZEPHYR_TOOLCHAIN_VARIANT="espressif"

ENVEOF

# Create project structure
echo "Creating project structure..."
mkdir -p /workspace/projects/smart_sleep_monitor/src
mkdir -p /workspace/projects/smart_sleep_monitor/include
mkdir -p /workspace/projects/smart_sleep_monitor/boards

# Create a simple web interface for port 8800
echo "Setting up web interface..."
cat > /workspace/web_interface.py << 'WEBEOF'
#!/usr/bin/env python3
from http.server import SimpleHTTPRequestHandler, HTTPServer
import os
import json

class CustomHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory='/workspace', **kwargs)
    
    def do_GET(self):
        if self.path == '/status':
            self.send_response(200)
            self.send_header('Content-type', 'application/json')
            self.end_headers()
            status = {
                "project": "Smart Sleep Environment Monitor",
                "board": "ESP32-S3-DevKitC",
                "status": "ready",
                "zephyr": "initialized",
                "esp_idf": "available"
            }
            self.wfile.write(json.dumps(status).encode())
        else:
            super().do_GET()

def run_server():
    port = 8800
    server_address = ('', port)
    httpd = HTTPServer(server_address, CustomHandler)
    print(f'Smart Sleep Monitor - Web Interface: http://localhost:{port}')
    print(f'System Status: http://localhost:{port}/status')
    httpd.serve_forever()

if __name__ == '__main__':
    run_server()
WEBEOF

chmod +x /workspace/web_interface.py

echo ""
echo "=========================================="
echo "  Setup Complete!"
echo "=========================================="
echo "SSH Access:    ssh vscode@localhost -p 2222"
echo "Web Interface: http://localhost:8800"
echo "Password:      password"
echo ""
echo "Next steps:"
echo "1. Connect to container via VS Code Remote SSH"
echo "2. Start developing your Smart Sleep Monitor!"
echo "=========================================="