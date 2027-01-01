# kaset karelerini tek tabakada birlestirir: kaset_tabaka.sh ilk son sutun cikti
cd "$(dirname "$0")/../../Saved/Karakol/kaset"; F=$(ls /c/Users/KULLANICI/AppData/Local/Microsoft/WinGet/Packages/Gyan*/*/bin/ffmpeg.exe|head -1)
n=0; L=(); for i in $(seq $1 $2); do for f in $(ls k$(printf %02d $i)_*.png); do L+=(-i $f); n=$((n+1)); done; done
fc=""; lay=""; for ((k=0;k<n;k++)); do fc+="[$k]scale=${5:-460}:-2[a$k];"; done; for ((k=0;k<n;k++)); do fc+="[a$k]"; done
W=${5:-460}; H=$((W*9/16)); H=$((H/2*2)); for ((k=0;k<n;k++)); do lay+="$((k%$3*W))_$((k/$3*H))|"; done
"$F" -v error -y "${L[@]}" -filter_complex "${fc}xstack=inputs=$n:layout=${lay%|}:fill=black" -frames:v 1 -update 1 $4
