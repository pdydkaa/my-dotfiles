./bar.sh &
wl-paste --type text --watch xclip -selection clipboard &
pkill -TERM -f SnowVPNCore
pkill -TERM -f snowvpn
sleep 1
