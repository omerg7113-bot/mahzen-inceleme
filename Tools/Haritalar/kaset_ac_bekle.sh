# kaset listesinin n. kez acilmasini bekler
cd "$(dirname "$0")/../.."; for i in $(seq 1 50); do [ $(grep -c "kayit acildi" Saved/Logs/MyProject2.log) -ge $1 ] && break; sleep 1; done; sleep 4; grep -c "kayit acildi" Saved/Logs/MyProject2.log; grep -c "Critical error" Saved/Logs/MyProject2.log
