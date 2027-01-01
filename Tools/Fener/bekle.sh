# bekle.sh <etiket>: olcumu bekler (en cok ~56 sn), ozeti yazar, gorseli birlestirir
cd "$(dirname "$0")/../.."; for i in $(seq 1 27); do [ -s Saved/Fener/$1.json ] && break; grep -a "FENEROLC hata" Saved/Logs/MyProject2.log | tail -1; sleep 2; done
"/c/Program Files/Epic Games/UE_5.6/Engine/Binaries/ThirdParty/Python3/Win64/python.exe" -X utf8 Tools/Fener/oku.py $1 && bash Tools/Fener/birlestir.sh $1
