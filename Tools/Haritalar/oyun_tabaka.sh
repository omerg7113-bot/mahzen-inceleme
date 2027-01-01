# oyun_tabaka.sh onek cikti [sutun=2] [genislik=960] : Saved/Karakol/oyun/<onek>NN.png karelerini oldugu gibi (aydinlatmadan) birlestirir
cd "$(dirname "$0")/../../Saved/Karakol/oyun"; FF=$(command -v ffmpeg || find /c/Users/KULLANICI/AppData/Local/Microsoft/WinGet -name ffmpeg.exe 2>/dev/null | head -1); C=${3:-2}; W=${4:-960}; H=$((W*9/16))
i=""; l=""; f=""; n=0; for k in $1[0-9][0-9].png; do i="$i -i $k"; f="$f[$n:v]scale=$W:$H[a$n];"; v="$v[a$n]"; l="$l$(( (n%C)*W ))_$(( (n/C)*H ))|"; n=$((n+1)); done
"$FF" -loglevel fatal -y $i -filter_complex "$f${v}xstack=inputs=$n:layout=${l%|}:fill=black" -q:v 3 -frames:v 1 ../$2.jpg; ls -la ../$2.jpg
