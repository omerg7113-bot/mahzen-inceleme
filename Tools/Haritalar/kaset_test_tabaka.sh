# $1: BITTI sayisi. 22-33 numarali test karelerini 4x3 birlestirir
cd "$(dirname "$0")/../.."; bash Tools/Haritalar/kaset_cek.sh $1; cd Saved/Karakol/kaset; ff=$(ls /c/Users/KULLANICI/AppData/Local/Microsoft/WinGet/Packages/Gyan*/*/bin/ffmpeg.exe | head -1)
g=""; f=""; n=0; for i in $(seq 22 33); do g="$g -i k${i}_0500.png"; f="$f[$n]scale=512:-1,eq=gamma=1.5[v$n];"; n=$((n+1)); done
"$ff" -v error -y $g -filter_complex "$f[v0][v1][v2][v3]hstack=4[a];[v4][v5][v6][v7]hstack=4[b];[v8][v9][v10][v11]hstack=4[c];[a][b][c]vstack=3" test.png
