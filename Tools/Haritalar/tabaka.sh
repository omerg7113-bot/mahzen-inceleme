# tabaka.sh onek cikti a b : 3 sutunlu tabaka (oyundan aydinlik)
cd "$(dirname "$0")/../../Saved/Karakol"; FF=$(command -v ffmpeg || find /c/Users/KULLANICI/AppData/Local/Microsoft/WinGet -name ffmpeg.exe 2>/dev/null | head -1)
i=""; l=""; n=0; for k in $(seq -f %02g $3 $4); do f=$1$k.png; [ -f $f ] || continue; i="$i -i $f"; l="$l$(( (n%3)*640 ))_$(( (n/3)*360 ))|"; n=$((n+1)); done
"$FF" -loglevel fatal -y $i -filter_complex "xstack=inputs=$n:layout=${l%|}:fill=black,eq=gamma=1.5" -q:v 3 -frames:v 1 $2.jpg; ls -la $2.jpg
