#!/usr/bin/env bash
# setup.sh - convenience wrapper for cpp_stm32f303_sand.
#
#   ./setup.sh build           configure + build firmware
#   ./setup.sh flash           build then flash main firmware via st-flash
#   ./setup.sh flash-monitor   build + flash firmware, then open serial monitor
#   ./setup.sh clean           wipe build/
#
#   ./setup.sh host-test       build + run portable unit tests on the host
#   ./setup.sh target-test     build + flash test_app, then open serial monitor
#   ./setup.sh monitor [PORT]  open serial monitor (115200 8N1) on the VCP
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

detect_port() {
    ls /dev/cu.usbmodem* 2>/dev/null | head -n1 ||
        ls /dev/tty.usbmodem* 2>/dev/null | head -n1
}
build_dir()   { echo "$SCRIPT_DIR/build/$1"; }

wait_for_port() {
    local port="${1:-}"
    local deadline=$((SECONDS + 8))

    while [[ $SECONDS -lt $deadline ]]; do
        if [[ -n "$port" && -e "$port" ]]; then
            echo "$port"
            return 0
        fi

        port="$(detect_port)"
        if [[ -n "$port" ]]; then
            echo "$port"
            return 0
        fi

        sleep 0.2
    done

    return 1
}

open_monitor() {
    local port="$1"
    local reset_target="${2:-}"
    cleanup_stale_monitor_holders "$port"
    if [[ "$reset_target" == "reset" ]]; then
        (sleep 1; st-flash reset >/dev/null 2>&1 || true) &
    fi

    echo "Connecting to $port at 115200 (Ctrl-A k to quit screen)"
    exec screen "$port" 115200
}

cleanup_stale_monitor_holders() {
    local port="$1"
    local pids=""
    local pid=""

    pids="$(stale_monitor_pids "$port")"
    [[ -z "$pids" ]] && return 0

    for pid in $pids; do
        echo "Stopping stale serial monitor on $port (pid $pid)"
        kill "$pid" 2>/dev/null || true
    done

    for _ in 1 2 3 4 5; do
        [[ -z "$(stale_monitor_pids "$port")" ]] && return 0
        sleep 0.2
    done

    for pid in $(stale_monitor_pids "$port"); do
        echo "Forcing stale serial monitor to exit (pid $pid)"
        kill -KILL "$pid" 2>/dev/null || true
    done

    sleep 0.2
}

stale_monitor_pids() {
    local port="$1"
    local pid=""
    local command=""

    while IFS= read -r line; do
        case "$line" in
            p*)
                pid="${line#p}"
                command=""
                ;;
            c*)
                command="${line#c}"
                case "$command" in
                    screen|cat)
                        echo "$pid"
                        ;;
                esac
                ;;
        esac
    done < <(lsof -F pc "$port" 2>/dev/null || true)
}

ensure_cube() {
    if [[ -z "${STM32CUBEF3_DIR:-}" ]]; then
        echo "ERROR: STM32CUBEF3_DIR is not set." >&2
        echo "  git clone https://github.com/STMicroelectronics/STM32CubeF3 ~/STM32CubeF3" >&2
        echo "  export STM32CUBEF3_DIR=\$HOME/STM32CubeF3" >&2
        return 1
    fi
}

ensure_arm_gcc() {
    if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
        echo "ERROR: arm-none-eabi-gcc not found." >&2
        echo "  brew install --cask gcc-arm-embedded" >&2
        return 1
    fi
}

generator_flag() {
    if command -v ninja >/dev/null 2>&1; then echo "-GNinja"; else echo ""; fi
}

cmd="${1:-build}"
shift || true

case "$cmd" in
    build)
        ensure_arm_gcc; ensure_cube
        cmake -S . -B "$(build_dir firmware)" $(generator_flag)
        cmake --build "$(build_dir firmware)"
        ;;
    flash)
        ensure_arm_gcc; ensure_cube
        cmake -S . -B "$(build_dir firmware)" $(generator_flag)
        cmake --build "$(build_dir firmware)"
        st-flash --reset write "$(build_dir firmware)/cpp_stm32f303_sand.bin" 0x08000000
        ;;
    flash-monitor)
        ensure_arm_gcc; ensure_cube
        cmake -S . -B "$(build_dir firmware)" $(generator_flag)
        cmake --build "$(build_dir firmware)"
        st-flash --reset write "$(build_dir firmware)/cpp_stm32f303_sand.bin" 0x08000000
        if port="$(wait_for_port "${1:-}")"; then
            open_monitor "$port"
        else
            echo "Flashed, but no serial device found under /dev/cu.usbmodem*"
        fi
        ;;
    clean)
        rm -rf build
        ;;
    host-test)
        cmake -S host_test -B "$(build_dir host)" $(generator_flag)
        cmake --build "$(build_dir host)"
        "$(build_dir host)/host_test"
        ;;
    target-test)
        ensure_arm_gcc; ensure_cube
        cmake -S test_app -B "$(build_dir test_app)" $(generator_flag)
        cmake --build "$(build_dir test_app)"
        st-flash write "$(build_dir test_app)/cpp_stm32f303_sand_test_app.bin" 0x08000000
        if port="$(wait_for_port "${1:-}")"; then
            open_monitor "$port" reset
        else
            echo "Flashed, but no serial device found under /dev/cu.usbmodem*"
        fi
        ;;
    monitor)
        port="$(wait_for_port "${1:-}")" || { echo "No serial device found" >&2; exit 1; }
        open_monitor "$port"
        ;;
    freertos-ex01)
        ensure_arm_gcc; ensure_cube
        src="freertos_exercises/ex01_basic_tasks"
        cmake -S "$src" -B "$(build_dir freertos_ex01)" $(generator_flag)
        cmake --build "$(build_dir freertos_ex01)"
        st-flash write "$(build_dir freertos_ex01)/freertos_ex01.bin" 0x08000000
        if port="$(wait_for_port "${1:-}")"; then
            open_monitor "$port" reset
        else
            echo "Flashed, but no serial device found under /dev/cu.usbmodem*"
        fi
        ;;
    *)
        echo "Usage: $0 {build|flash|flash-monitor|clean|host-test|target-test|monitor [port]|freertos-ex01}" >&2
        exit 1
        ;;
esac
