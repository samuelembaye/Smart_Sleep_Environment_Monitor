\# Zephyr ESP32-S3 Development Environment (SSEM Project)



This Dockerfile builds a complete development container for Zephyr RTOS on \*\*Espressif ESP32-S3\*\* boards.



It’s part of the \*\*Smart Sleep Environment Monitor (SSEM)\*\* project, and includes:

\- Zephyr SDK v0.16.8 with ESP32, ESP32-S2, ESP32-S3 toolchains  

\- VS Code Server with CMake, C++ Tools, and DeviceTree extensions  

\- Python environment with `west`, `esptool`, `pyserial`  

\- SSH and remote access support  



\## 🐳 Usage

```bash

docker build -f Dockerfile.espressif -t env-zephyr-espressif .

docker run --rm -it -p 2222:22 -p 8800:8800 -v "${PWD}\\workspace:/workspace" env-zephyr-espressif



