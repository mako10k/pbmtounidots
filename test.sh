#!/bin/bash

cols=$(tput cols)
rows=$(tput lines)

cols=$((cols * 2 - 1))
rows=$((rows * 4 - 1))

exec 2>/dev/null

curl -s http://webcam.wni.co.jp/NME23164/00.jpg \
 | jpegtopnm \
 | pamscale -xysize $cols $rows \
 | ppmtopgm \
 | pgmedge \
 | pnminvert \
 | pamditherbw \
 | pbmtounidots -