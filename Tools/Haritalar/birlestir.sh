# birlestir.sh onek cikti : Saved/Karakol/<onek>*.png -> 2 sutunlu jpg (oyunda oldugundan aydinlik)
cd "$(dirname "$0")/../../Saved/Karakol"; FF=$(command -v ffmpeg || find /c/Users/KULLANICI/AppData/Local/Microsoft/WinGet -name ffmpeg.exe 2>/dev/null | head -1)
i=""; l=""; n=0; for f in $1*.png; do i="$i -i $f"; l="$l$(( (n%2)*560 ))_$(( (n/2)*315 ))|"; n=$((n+1)); done
"$FF" -loglevel fatal -y $i -filter_complex "xstack=inputs=$n:layout=${l%|}:fill=black,eq=gamma=1.5" -q:v 2 -frames:v 1 $2.jpg; ls -la $2.jpg
