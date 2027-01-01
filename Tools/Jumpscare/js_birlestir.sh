# js_birlestir.sh ETIKET SUTUN
cd "$(dirname "$0")/../../Saved/Js"; n=$(ls $1_[0-9][0-9].png | wc -l); ffmpeg -loglevel error -y -start_number 0 -i $1_%02d.png -vf "scale=640:-1,tile=${2:-3}x$(( (n+${2:-3}-1)/${2:-3} ))" -frames:v 1 $1.jpg; echo "$n kare"
