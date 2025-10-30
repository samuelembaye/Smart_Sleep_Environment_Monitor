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
                "features": ["temperature", "humidity", "motion", "wireless"]
            }
            self.wfile.write(json.dumps(status).encode())
        elif self.path == '/':
            # Redirect root to status page
            self.send_response(302)
            self.send_header('Location', '/status')
            self.end_headers()
        else:
            super().do_GET()

def run_server():
    port = 8800
    server_address = ('', port)
    httpd = HTTPServer(server_address, CustomHandler)
    print(f'🚀 Smart Sleep Environment Monitor')
    print(f'📊 Web Interface: http://localhost:{port}')
    print(f'📈 Status API: http://localhost:{port}/status')
    print(f'📁 File Browser: http://localhost:{port}/')
    httpd.serve_forever()

if __name__ == '__main__':
    run_server()