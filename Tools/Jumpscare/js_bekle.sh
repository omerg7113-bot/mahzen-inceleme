# js_bekle.sh ONCEKI_SAYI ETIKET SUTUN
cd "$(dirname "$0")/../.."; for i in $(seq 1 50); do [ $(grep -ac "JSCEK bitti" Saved/Logs/MyProject2.log) -gt $1 ] && break; sleep 1; done; grep -a "JSCEK bitti" Saved/Logs/MyProject2.log | tail -1 | cut -c1-900; bash Tools/Jumpscare/js_birlestir.sh $2 $3
