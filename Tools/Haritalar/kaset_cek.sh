# kaset_cek.sh : son KasetKare komutunun bitmesini bekler
cd "$(dirname "$0")/../.."; n=${1:-1}; for i in $(seq 1 60); do [ $(grep -c "KasetKare BITTI" Saved/Logs/MyProject2.log) -ge $n ] && break; sleep 1; done; grep -c "KasetKare BITTI" Saved/Logs/MyProject2.log
