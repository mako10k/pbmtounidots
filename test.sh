#!/bin/bash

cols=$(tput cols)
rows=$(tput lines)

cols=$((cols * 2 - 1))
rows=$((rows * 4 - 1))

exec 2>/dev/null

curl -s https://cam.fujigoko.tv/livecam3/cam1_611.jpg \
 | jpegtopnm \
 | pamscale -xysize $cols $rows \
 | ppmtopgm \
 | pgmedge \
 | pgmnorm \
 | pnminvert \
 | pamditherbw -fs \
 | pgmtopbm \
 | pbmtounidots -