#!/bin/bash
# topla.sh onek cikti baslangic sayi sutun : oyun/<onek>NN.png karelerini tek gorselde toplar
cd "$(dirname "$0")/../../Saved/Karakol/oyun"; ffmpeg -loglevel error -y -start_number $3 -i "$1%02d.png" -frames:v 1 -vf "scale=640:-1,eq=gamma=1.25,tile=$5x$(( ($4+$5-1)/$5 )):nb_frames=$4" -q:v 3 "../$2.jpg"
