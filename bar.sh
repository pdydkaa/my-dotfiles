#!/bin/bash
# --- SYSTEM THEME SPECIFICATIONS ---
FONT="Times New Roman Mono:size=12"
BG_COLOR="0xdcd7e4"
FG_COLOR="0x9d95ac"
OUTPUT_MONITOR="eDP-1"

# =====================================================================
# 1. UPPER BAR ENGINE (Pure Bash Time)
# =====================================================================
lower_clock_stream() {
    while true; do
        printf "%%{l} %(%Y.%m.%d / %H:%M:%S)T\n" -1
        sleep 1
    done
}

lower_clock_stream | zelbar \
    -o "${OUTPUT_MONITOR}" \
    -btm \
    -L 1 \
    -g 142:24 \
    -a 0 \
    -m 0:0:4:4 \
    -fn "${FONT}" \
    -B "${BG_COLOR}" \
    -F "${FG_COLOR}" &

sleep 0.02

# =====================================================================
# 2. LOWER BAR ENGINE (Event-Driven Audio & Staggered Async Background)
# =====================================================================
upper_status_stream() {
    # Establish shared state files in memory to avoid process blocking
    local state_dir="/run/user/$(id -u)/zelbar_status"
    mkdir -p "$state_dir"
    local net_bat_file="$state_dir/net_bat.tmp"
    
    local bat_cap_file="/sys/class/power_supply/BAT1/capacity"
    local has_bat=0
    [ -f "$bat_cap_file" ] && has_bat=1

    # --- 2a. Async Background Workers (Polled every 5s into ramfs) ---
    (
        while true; do
            # Network Processing
            if grep -q "wlp8s0" /proc/net/route 2>/dev/null; then
                ESSID=$(iwgetid -r 2>/dev/null || echo "Connected")
                NET_DATA="  ${ESSID}"
            elif grep -q "eth" /proc/net/route 2>/dev/null; then
                NET_DATA="  Connected"
            else
                NET_DATA="nuh uh"
            fi

            # Battery Processing
            if [ "$has_bat" -eq 1 ]; then
                read -r CAPACITY < "$bat_cap_file" 2>/dev/null
                if [ -n "$CAPACITY" ]; then
                    if [ "$CAPACITY" -lt 15 ]; then B_ICON="  ";
                    elif [ "$CAPACITY" -lt 30 ]; then B_ICON="  ";
                    elif [ "$CAPACITY" -lt 60 ]; then B_ICON="  ";
                    elif [ "$CAPACITY" -lt 95 ]; then B_ICON="  ";
                    else B_ICON="  "; fi
                    BAT_DATA="${B_ICON}${CAPACITY}%"
                else
                    BAT_DATA="  ???"
                fi
            else
                BAT_DATA="  AC"
            fi

            # Save to temporary tmpfs file
            echo "${NET_DATA} | ${BAT_DATA}" > "$net_bat_file"
            sleep 5
        done
    ) &
    local bg_pid=$!

    # Clean up background process if this stream loop exits
    trap 'kill $bg_pid 2>/dev/null' EXIT

    # Helper function to generate current text
    get_full_status() {
       # Audio Calculation using pure Bash string parsing over wpctl
       if wp_out=$(wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null); then
           if [[ "$wp_out" == *"[MUTED]"* ]]; then
               AUDIO_DATA="  no.."
           else
               VOL_STR="${wp_out##* }"
                
               # Math fix: strip decimal and subtract base to eliminate octal interpretation
               CLEAN_VOL="${VOL_STR//./}"
               VOLUME=$((1${CLEAN_VOL} - 1000))

               if [ "$VOLUME" -lt 33 ]; then ICON=""; elif [ "$VOLUME" -lt 66 ]; then ICON=""; else ICON=" "; fi
               AUDIO_DATA="${ICON} ${VOLUME}%"
           fi
       else
           AUDIO_DATA="  no.."
       fi

       # Pull the cached network/battery data or wait briefly if file is building
       IFS='|' read -r NET_BLOCK BAT_BLOCK < "$net_bat_file" 2>/dev/null
        
       echo "%{l} ${NET_BLOCK:-  Searching...} ${AUDIO_DATA} ${BAT_BLOCK:-  AC}"
   }


    # Initial paint on startup
    sleep 0.1
    get_full_status

    # --- 2b. The Event Listener Loop ---
    # pactl subscribe prints a message instantly whenever an audio event happens.
    # The read loop intercepts this text stream and flushes a bar update.
    pactl subscribe 2>/dev/null | grep --line-buffered "sink" | while read -r _; do
        get_full_status
    done
}

upper_status_stream | zelbar \
    -o "${OUTPUT_MONITOR}" \
    -btm \
    -L 1 \
    -g 196:24 \
    -a 0 \
    -m 0:0:4:4 \
    -fn "${FONT}" \
    -B "${BG_COLOR}" \
    -F "${FG_COLOR}" &

wait
